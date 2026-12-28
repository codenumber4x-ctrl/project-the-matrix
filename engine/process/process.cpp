#include "engine/process/process.hpp"

#include <fcntl.h>
#include <signal.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <format>
#include <string_view>
#include <thread>

extern char** environ;

namespace matrix::engine {
namespace {

std::atomic<unsigned> times_ended{0};  ///< a waiting call stops when this changes

}  // namespace

std::vector<char*> as_c_list(std::vector<std::string>& words) {
    std::vector<char*> list;
    for (auto& word : words) list.push_back(word.data());
    list.push_back(nullptr);
    return list;
}

std::vector<std::string> environment_with(std::vector<std::string> ours) {
    const std::size_t count = ours.size();
    for (char** entry = environ; *entry != nullptr; ++entry) {
        // With two equal names some programs use the first and others the last, so only ours is given.
        const std::string_view old(*entry);
        const auto name = old.substr(0, old.find('=') + 1);
        const bool replaced = std::any_of(ours.begin(), ours.begin() + static_cast<std::ptrdiff_t>(count),
                                          [&](const auto& one) { return one.starts_with(name); });
        if (!replaced) ours.emplace_back(old);
    }
    return ours;
}

void end_programs() { ++times_ended; }

Outcome<ProcessResult> run_program(const std::vector<std::string>& command,
                                   const std::filesystem::path& folder, const std::filesystem::path& log,
                                   Seconds limit, const std::vector<std::string>& extra_environment,
                                   const std::atomic<bool>* stop, bool keep_log) {
    using Clock = std::chrono::steady_clock;
    auto words = command;
    auto environment = environment_with(extra_environment);

    posix_spawn_file_actions_t files;
    posix_spawn_file_actions_init(&files);
    posix_spawn_file_actions_addopen(&files, 0, "/dev/null", O_RDONLY, 0);
    posix_spawn_file_actions_addopen(&files, 1, log.c_str(),
                                     O_WRONLY | O_CREAT | (keep_log ? O_APPEND : O_TRUNC), 0644);
    posix_spawn_file_actions_adddup2(&files, 1, 2);
    posix_spawn_file_actions_addchdir_np(&files, folder.c_str());
    posix_spawnattr_t options;
    posix_spawnattr_init(&options);
    posix_spawnattr_setflags(&options, POSIX_SPAWN_SETPGROUP);  // its own group, so all of it can be ended

    const unsigned ended_before = times_ended;
    const auto start = Clock::now();
    pid_t process = 0;
    const int failed = posix_spawn(&process, words.at(0).c_str(), &files, &options, as_c_list(words).data(),
                                   as_c_list(environment).data());
    posix_spawn_file_actions_destroy(&files);
    posix_spawnattr_destroy(&options);
    if (failed != 0) {
        return Problem{"E-TOOL", std::format("{} did not start: {}", words[0], std::strerror(failed)),
                       "Check that the tool is installed"};
    }
    int status = 0;
    while (true) {
        const pid_t done = ::waitpid(process, &status, WNOHANG);
        if (done == process) break;
        if (done < 0 && errno != EINTR) {
            return Problem{"E-TOOL", std::format("{} was lost", words[0]), "Run it again"};
        }
        const bool asked = times_ended != ended_before || (stop != nullptr && *stop);
        if (asked || Seconds(Clock::now() - start) > limit) {
            ::kill(-process, SIGKILL);
            ::waitpid(process, &status, 0);
            if (asked) return Problem{"E-TOOL", std::format("{} was stopped", words[0]), "Run it again"};
            return Problem{
                "E-TOOL",
                std::format("{} was ended after {} s", words[0], std::round(1e3 * limit.count()) / 1e3),
                "Allow more time, or make the model smaller"};
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    const double seconds = std::chrono::duration<double>(Clock::now() - start).count();
    return ProcessResult{WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status), seconds};
}

Outcome<std::filesystem::path> find_tool(const std::string& tool, const std::string& program) {
    namespace fs = std::filesystem;
    const char* set = std::getenv("MATRIX_TOOLS");
    // Full path, because the program is started from another folder.
    const fs::path place = set != nullptr && *set != '\0' ? fs::absolute(set) : fs::path(MATRIX_TOOLS_FOLDER);
    if (const auto path = place / tool / "bin" / program; ::access(path.c_str(), X_OK) == 0) return path;
    return Problem{"E-MISSING", std::format("{} is not installed", tool),
                   std::format("Run: pixi run -e tools {}", tool)};
}

}  // namespace matrix::engine
