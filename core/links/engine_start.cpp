// Finds or starts the engine.
#include <fcntl.h>
#include <signal.h>
#include <spawn.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <chrono>
#include <cstring>
#include <format>
#include <thread>

#include "core/files/atomic_write.hpp"
#include "core/links/engine_client.hpp"

extern char** environ;

namespace fs = std::filesystem;

namespace matrix::links {
namespace {

using namespace std::chrono_literals;
constexpr auto kLongestStart = 30s;  ///< the first start after a restart of the computer reads much from disk

std::string setting(const char* name, const char* standard) {
    const char* value = std::getenv(name);
    return value != nullptr && *value != '\0' ? value : standard;
}

std::string python_folder() { return setting("MATRIX_PYTHON_FOLDER", MATRIX_PYTHON_FOLDER); }

fs::path runtime_folder() {
    if (const auto chosen = setting("MATRIX_ENGINE_FOLDER", ""); !chosen.empty()) return fs::absolute(chosen);
    std::error_code ignored;
    const fs::path place = setting("XDG_RUNTIME_DIR", "");
    if (place.is_absolute() && fs::is_directory(place, ignored)) return place / "matrix";
    return std::format("/tmp/matrix-{}", ::getuid());
}

std::string last_line(const fs::path& log) {
    const auto text = files::read_all(log);
    if (!text) return "";
    auto all = text.value().substr(0, text.value().find_last_not_of('\n') + 1);
    return all.substr(all.find_last_of('\n') + 1);
}

Outcome<pid_t> start_engine(const fs::path& address, const fs::path& log) {
    const auto program = setting("MATRIX_PYTHON", MATRIX_PYTHON);
    std::vector<std::string> words{program, "-m", "matrix.engine.service", address.string()};
    // A folder or package of someone else must never be loaded.
    std::vector<std::string> environment{"PYTHONPATH=" + python_folder(), "PYTHONSAFEPATH=1",
                                         "PYTHONNOUSERSITE=1"};
    for (char** entry = environ; *entry != nullptr; ++entry) {
        if (const std::string_view old(*entry); !old.starts_with("PYTHON")) environment.emplace_back(old);
    }
    const auto as_c_list = [](std::vector<std::string>& list) {
        std::vector<char*> pointers;
        for (auto& one : list) pointers.push_back(one.data());
        pointers.push_back(nullptr);
        return pointers;
    };

    posix_spawn_file_actions_t files;
    posix_spawn_file_actions_init(&files);
    posix_spawn_file_actions_addopen(&files, 0, "/dev/null", O_RDONLY, 0);
    posix_spawn_file_actions_addopen(&files, 1, log.c_str(), O_WRONLY | O_CREAT | O_APPEND, 0600);
    posix_spawn_file_actions_adddup2(&files, 1, 2);
    posix_spawn_file_actions_addclosefrom_np(&files, 3);
    posix_spawn_file_actions_addchdir_np(&files, "/");  // so that no folder is kept busy
    posix_spawnattr_t options;
    posix_spawnattr_init(&options);
    posix_spawnattr_setflags(&options, POSIX_SPAWN_SETSID);  // it goes on when our window or shell closes
    pid_t process = 0;
    const int failed = ::posix_spawn(&process, program.c_str(), &files, &options, as_c_list(words).data(),
                                     as_c_list(environment).data());
    posix_spawn_file_actions_destroy(&files);
    posix_spawnattr_destroy(&options);
    if (failed != 0) {
        return Problem{"E-ENGINE",
                       std::format("The engine did not start: {}: {}", program, std::strerror(failed)),
                       "Install The Matrix again"};
    }
    return process;
}

}  // namespace

Outcome<fs::path> engine_address() {
    const auto folder = runtime_folder();
    std::error_code failed;
    fs::create_directories(folder.parent_path(), failed);
    ::mkdir(folder.c_str(), 0700);
    struct stat found{};
    if (::lstat(folder.c_str(), &found) != 0 || !S_ISDIR(found.st_mode)) {
        return Problem{"E-ENGINE", std::format("The folder {} cannot be made", folder.string()),
                       "Free space, or set MATRIX_ENGINE_FOLDER to another folder"};
    }
    if (found.st_uid != ::getuid() || (found.st_mode & 077) != 0) {
        return Problem{"E-ENGINE", std::format("Other users can open the folder {}", folder.string()),
                       "Remove it, or set MATRIX_ENGINE_FOLDER to a folder that only you can open"};
    }
    const auto address =
        folder / std::format("{:08x}.sock", std::hash<std::string>{}(python_folder()) & 0xffffffffU);
    if (address.string().size() >= sizeof(sockaddr_un::sun_path)) {
        return Problem{"E-ENGINE", std::format("The path {} is too long for a socket", address.string()),
                       "Set MATRIX_ENGINE_FOLDER to a shorter path"};
    }
    return address;
}

bool engine_answers(const fs::path& address) {
    const int channel = ::socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (channel < 0) return false;
    sockaddr_un place{};
    place.sun_family = AF_UNIX;
    address.string().copy(place.sun_path, sizeof place.sun_path - 1);
    const bool there = ::connect(channel, reinterpret_cast<const sockaddr*>(&place), sizeof place) == 0;
    ::close(channel);
    return there;
}

std::optional<Problem> reach_engine(const fs::path& address) {
    if (engine_answers(address)) return std::nullopt;
    const auto log = address.parent_path() / "engine.log";
    const auto process = start_engine(address, log);
    if (!process) return process.problem();
    const auto until = std::chrono::steady_clock::now() + kLongestStart;
    bool ended = false;
    int status = 0;
    while (std::chrono::steady_clock::now() < until) {
        if (engine_answers(address)) return std::nullopt;
        ended = ended || ::waitpid(process.value(), &status, WNOHANG) == process.value();
        // Code 0 means that another program was faster and starts the engine just now.
        if (ended && status != 0) break;
        std::this_thread::sleep_for(20ms);
    }
    return Problem{"E-ENGINE", std::format("The engine did not start: {}", last_line(log)),
                   std::format("Start it again. Its messages are in {}", log.string())};
}

}  // namespace matrix::links
