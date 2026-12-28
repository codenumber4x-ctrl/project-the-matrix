#include "adapters/contract/adapter.hpp"

#include <algorithm>
#include <cstdlib>
#include <format>
#include <fstream>
#include <map>
#include <thread>

#include "adapters/contract/tools.hpp"
#include "core/files/atomic_write.hpp"
#include "core/files/scratch.hpp"

namespace matrix::adapters {
namespace {

namespace fs = std::filesystem;

constexpr std::size_t kLongestText = 20'000;  // what an answer may hold. All of it went to `progress`

/// Hands on whole lines that were added to a file.
class Follower {
  public:
    explicit Follower(const fs::path& file) : file_(file) {}
    void tell(Progress& progress, bool at_end) {
        std::ifstream in(file_, std::ios::binary);
        in.seekg(read_);
        for (std::string line; std::getline(in, line);) {
            if (in.eof() && !at_end) return;  // the program is still writing this line
            read_ += static_cast<std::streamoff>(line.size() + 1);
            if (progress.tell) progress.tell(-1.0, line);
        }
    }

  private:
    fs::path file_;
    std::streamoff read_ = 0;
};

std::map<fs::path, fs::file_time_type> files_in(const fs::path& folder) {
    std::map<fs::path, fs::file_time_type> found;
    std::error_code ignored;
    for (const auto& entry : fs::recursive_directory_iterator(folder, ignored)) {
        if (entry.is_regular_file()) found[entry.path()] = entry.last_write_time();
    }
    return found;
}

}  // namespace

Outcome<engine::ProcessResult> run_and_tell(const std::vector<std::string>& command, const fs::path& folder,
                                            const fs::path& log, engine::Seconds limit,
                                            const std::vector<std::string>& environment, Progress& progress) {
    Follower follower(log);
    std::error_code ignored;
    fs::remove(log, ignored);
    std::jthread watcher([&](const std::stop_token& done) {
        while (!done.stop_requested()) {
            if (progress.stop) engine::end_programs();
            follower.tell(progress, false);
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
    });
    auto run = engine::run_program(command, folder, log, limit, environment);
    watcher.request_stop();
    watcher.join();
    follower.tell(progress, true);
    return run;
}

Outcome<fs::path> Adapter::program() const {
    if (const auto linked = linked_program(card_.name); !linked.empty()) return linked;
    if (const fs::path path = card_.program; path.is_absolute()) {
        if (fs::exists(path)) return path;
        return Problem{"E-MISSING", std::format("{} is not at {}", card_.name, card_.program),
                       "Correct the path in its plugin.yaml"};
    }
    if (card_.get.empty()) {
        return Problem{"E-MISSING", std::format("{} is not in $PATH", card_.program),
                       "Install it, or write its full path in plugin.yaml"};
    }
    return engine::find_tool(card_.name, card_.program);
}

Outcome<Result> Adapter::call(const Call&, const Json& feature, Progress&) const {
    return Problem{"E-INPUT",
                   std::format("{} of {} cannot be run alone", feature.value("name", ""), card_.name),
                   "Use it in a study, or run the tool with its own arguments"};
}

Outcome<Result> Adapter::run(const std::vector<std::string>& arguments, const fs::path& folder,
                             engine::Seconds limit, Progress& progress) const {
    const auto path = program();
    if (!path) return path.problem();
    if (!fs::is_directory(folder)) {
        return Problem{"E-NOTFOUND", std::format("There is no folder {}", folder.string()), "Check the name"};
    }
    const auto scratch = files::ScratchFolder::make();
    if (!scratch) return scratch.problem();
    const auto log = scratch.value().path() / "printed.txt";
    std::vector<std::string> command{path.value().string()};
    command.insert(command.end(), arguments.begin(), arguments.end());
    const auto run = run_and_tell(command, fs::absolute(folder), log, limit, environment(), progress);
    if (!run) return run.problem();
    auto printed = files::read_all(log);
    std::string text = printed ? std::move(printed.value()) : std::string();
    if (run.value().exit_code != 0) return read_error(run.value().exit_code, text);
    const bool cut = text.size() > kLongestText;
    if (cut) text.erase(0, text.size() - kLongestText);
    return Result{.value = {{"tool", card_.name},
                            {"exit_code", run.value().exit_code},
                            {"seconds", run.value().seconds},
                            {"text", text},
                            {"text_was_cut", cut}},
                  .warnings = {}};
}

Outcome<Result> Adapter::open_window(const fs::path& file, Progress& progress) const {
    if (card_.window.empty()) {
        return Problem{"E-INPUT", std::format("{} has no window of its own", card_.name),
                       std::format("Use its functions: matrix tool describe {}", card_.name)};
    }
    const auto set = [](const char* name) {
        const char* value = std::getenv(name);
        return value != nullptr && *value != '\0';
    };
    if (!set("DISPLAY") && !set("WAYLAND_DISPLAY")) {
        return Problem{"E-INPUT", "This computer has no screen, so no window can open",
                       "Work without the window: matrix results RUN --picture FILE"};
    }
    const auto path = program();
    if (!path) return path.problem();
    const auto window = path.value().parent_path() / card_.window;
    if (!file.empty() && !fs::is_regular_file(file)) {
        return Problem{"E-NOTFOUND", std::format("There is no file {}", file.string()), "Check the name"};
    }
    const auto scratch = files::ScratchFolder::make();
    if (!scratch) return scratch.problem();
    const auto folder = scratch.value().path() / "copy";
    fs::create_directory(folder);
    std::vector<std::string> command{window.string()};
    if (!file.empty()) {
        fs::copy_file(file, folder / file.filename());
        command.push_back((folder / file.filename()).string());
    }
    const auto before = files_in(folder);
    const auto run = run_and_tell(command, folder, scratch.value().path() / "printed.txt", kNoLimit,
                                  environment(), progress);
    if (!run) return run.problem();

    // What the user made is kept beside the original, under a new name. The original never changes.
    Json kept = Json::array();
    const auto home = file.empty() ? fs::current_path() : fs::absolute(file).parent_path();
    for (const auto& [now, time] : files_in(folder)) {
        const auto old = before.find(now);
        if (old != before.end() && old->second == time) continue;
        auto target =
            home / std::format("{}-from-{}{}", now.stem().string(), card_.name, now.extension().string());
        for (int i = 2; fs::exists(target); ++i) {
            target = home / std::format("{}-from-{}-{}{}", now.stem().string(), card_.name, i,
                                        now.extension().string());
        }
        std::error_code failed;
        fs::copy_file(now, target, failed);
        if (failed) {
            return Problem{"E-DISK",
                           std::format("{} cannot be written: {}", target.string(), failed.message()),
                           "Free space, or choose another disk"};
        }
        kept.push_back(target.string());
    }
    return Result{.value = {{"tool", card_.name}, {"changed", kept}}, .warnings = {}};
}

Problem Adapter::read_error(int exit_code, const std::string& printed) const {
    if (exit_code == 126 || exit_code == 127) {
        return {"E-MISSING", std::format("{} is there, but it does not start", card_.name),
                card_.get.empty() ? "Install it again" : std::format("Run: {}", card_.get)};
    }
    // Most tools end with their reason.
    const auto end = printed.find_last_not_of(" \t\r\n");
    const auto start = end == std::string::npos ? std::string::npos : printed.rfind('\n', end);
    const std::string last = end == std::string::npos
                                 ? "it printed nothing"
                                 : printed.substr(start == std::string::npos ? 0 : start + 1,
                                                  end - (start == std::string::npos ? 0 : start + 1) + 1);
    return {"E-TOOL", std::format("{} ended with code {}: {}", card_.name, exit_code, last.substr(0, 500)),
            "Read its messages, and correct the file or the arguments"};
}

}  // namespace matrix::adapters
