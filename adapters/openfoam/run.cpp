#include "adapters/openfoam/run.hpp"

#include <unistd.h>

#include <algorithm>
#include <format>
#include <fstream>

#include "core/files/atomic_write.hpp"

namespace fs = std::filesystem;

namespace matrix::openfoam {
namespace {

/// What was printed since `before`.
std::string printed_since(const fs::path& messages, std::uintmax_t before) {
    const auto text = files::read_all(messages);
    return text && text.value().size() > before ? text.value().substr(before) : "";
}

std::uintmax_t size_of(const fs::path& path) {
    std::error_code failed;
    const auto size = fs::file_size(path, failed);
    return failed ? 0 : size;
}

Outcome<double> run_words(const Task& task, std::vector<std::string> words, const std::string& program) {
    const auto before = size_of(task.messages);
    const auto done =
        engine::run_program(words, task.case_folder, task.messages, engine::Seconds(task.limits.time_s),
                            environment_of(task.bin), task.limits.stop, true);
    if (!done) return done.problem();
    if (done.value().exit_code == 0) return done.value().seconds;
    const auto reason = reason_in(printed_since(task.messages, before));
    return Problem{"E-TOOL",
                   std::format("OpenFOAM's {} ended with code {}: {}", program, done.value().exit_code,
                               reason.empty() ? "it gave no reason" : reason),
                   std::format("Correct the study, or read {}", task.messages.string())};
}

}  // namespace

std::vector<std::string> environment_of(const fs::path& bin) {
    // A package keeps lib and etc beside bin. The programs were built to look for them in these variables.
    std::error_code failed;
    const auto root = fs::canonical(bin / "..", failed);
    const auto lib = root / "lib";
    std::vector<std::string> all{"WM_PROJECT=OpenFOAM",
                                 "WM_PROJECT_DIR=" + root.string(),
                                 "FOAM_ETC=" + (root / "etc").string(),
                                 "FOAM_LIBBIN=" + lib.string(),
                                 "FOAM_APPBIN=" + bin.string(),
                                 "FOAM_SIGFPE=true",
                                 "OMP_NUM_THREADS=1",
                                 "LD_LIBRARY_PATH=" + lib.string()};
    // The part that joins several processes lies in a folder with the name of its MPI
    for (const auto& entry : fs::directory_iterator(lib, failed)) {
        const auto name = entry.path().filename().string();
        if (name == "sys-mpich" || !fs::exists(entry.path() / "libPstream.so")) continue;
        all.push_back("FOAM_MPI=" + name);
        break;
    }
    return all;
}

std::string reason_in(const std::string& messages) {
    const auto start = messages.rfind("FOAM FATAL");
    if (start == std::string::npos) {
        if (messages.find("Floating point exception") != std::string::npos ||
            messages.find("sigFpe") != std::string::npos) {
            return "the numbers grew without limit. Use smaller steps or cells, or a slower flow";
        }
        return "";
    }
    std::string reason;
    std::size_t line_start = messages.find('\n', start);
    while (line_start != std::string::npos && reason.size() < 600) {
        const auto line_end = messages.find('\n', line_start + 1);
        auto line = messages.substr(line_start + 1, line_end - line_start - 1);
        line_start = line_end;
        const auto from = line.find_first_not_of(" \t");
        line = from == std::string::npos ? "" : line.substr(from);
        // After its reason, OpenFOAM says where in its own code it stopped
        if (line.starts_with("From ") || line.starts_with("FOAM exiting") ||
            line.starts_with("FOAM aborting")) {
            break;
        }
        if (!line.empty()) reason += (reason.empty() ? "" : " ") + line;
    }
    return reason;
}

Outcome<double> run_task(const Task& task, const std::string& program,
                         const std::vector<std::string>& arguments) {
    const auto path = task.bin / program;
    if (program.find('/') != std::string::npos || ::access(path.c_str(), X_OK) != 0) {
        return Problem{"E-NOTFOUND", std::format("OpenFOAM has no program {}", program),
                       "Choose one from the list of its solvers"};
    }
    std::vector<std::string> words{path.string(), "-info-switch", "allowSystemOperations=0"};
    words.insert(words.end(), arguments.begin(), arguments.end());
    return run_words(task, std::move(words), program);
}

Outcome<double> run_shared(const Task& task, const std::string& program) {
    const auto split = files::write_safely(
        task.case_folder / "system" / "decomposeParDict",
        std::format("FoamFile {{ version 2.0; format ascii; class dictionary; object decomposeParDict; }}\n"
                    "numberOfSubdomains {};\nmethod scotch;\n",
                    task.limits.cores));
    if (!split) return split.problem();
    if (auto done = run_task(task, "decomposePar", {"-force", "-latestTime"}); !done) return done;
    const auto path = task.bin / program;
    if (::access(path.c_str(), X_OK) != 0) return run_task(task, program);  // says what is missing
    auto run = run_words(task,
                         {(task.bin / "mpiexec").string(), "-n", std::to_string(task.limits.cores),
                          path.string(), "-parallel", "-info-switch", "allowSystemOperations=0"},
                         program);
    // Also after a stop, so that all moments saved so far can be used
    auto last = task;
    last.limits.stop = nullptr;
    const auto joined = run_task(last, "reconstructPar", {"-newTimes"});
    if (!run) return run;
    return joined ? run : joined;
}

Outcome<double> make_cells(const Task& task, bool has_parts) {
    auto box = run_task(task, "blockMesh");
    if (!box || !has_parts) return box;
    auto fitted = run_task(task, "snappyHexMesh", {"-overwrite"});
    if (!fitted) return fitted;
    return box.value() + fitted.value();
}

}  // namespace matrix::openfoam
