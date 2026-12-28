#include "engine/jobs/worker_process.hpp"

#include <fcntl.h>
#include <signal.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

#include <array>
#include <cstring>
#include <format>
#include <thread>

#include "engine/process/process.hpp"

namespace matrix::engine {
namespace {

Problem not_started(int reason) {
    return {"E-ENGINE", std::format("The engine cannot start its worker: {}", std::strerror(reason)),
            "Close other programs, then run it again"};
}

const std::string& own_program() {
    static const std::string path = std::filesystem::read_symlink("/proc/self/exe").string();
    return path;
}

/// Its standard input and output are the two pipes, and its errors go where ours go. Gives an error number.
int spawn(pid_t& process, int input, int output, std::vector<std::string> environment) {
    std::vector<std::string> words{own_program(), "work"};
    auto entries = environment_with(std::move(environment));
    posix_spawn_file_actions_t files;
    posix_spawn_file_actions_init(&files);
    posix_spawn_file_actions_adddup2(&files, input, STDIN_FILENO);
    posix_spawn_file_actions_adddup2(&files, output, STDOUT_FILENO);
    posix_spawn_file_actions_addclosefrom_np(&files, 3);
    const int failed = ::posix_spawn(&process, words[0].c_str(), &files, nullptr, as_c_list(words).data(),
                                     as_c_list(entries).data());
    posix_spawn_file_actions_destroy(&files);
    return failed;
}

}  // namespace

Outcome<std::unique_ptr<WorkerProcess>> WorkerProcess::start(const Order& order,
                                                             std::vector<std::string> environment) {
    std::array<int, 2> to{-1, -1}, from{-1, -1};
    if (::pipe2(to.data(), O_CLOEXEC) != 0) return not_started(errno);
    if (::pipe2(from.data(), O_CLOEXEC) != 0) {
        const int reason = errno;
        for (const int file : to) ::close(file);
        return not_started(reason);
    }
    pid_t process = 0;
    const int failed = spawn(process, to[0], from[1], std::move(environment));
    ::close(to[0]);
    ::close(from[1]);  // so that the end of the worker is noticed
    if (failed != 0) {
        ::close(to[1]);
        ::close(from[0]);
        return not_started(failed);
    }
    std::unique_ptr<WorkerProcess> worker(new WorkerProcess(process, to[1], from[0]));
    send_line(worker->to_, as_json(order));  // a worker that is gone already is noticed when it is read
    return worker;
}

WorkerProcess::~WorkerProcess() {
    hang_up();
    wait(kLongestStop);
}

void WorkerProcess::hang_up() {
    for (int* file : {&to_, &from_}) {
        if (*file >= 0) ::close(*file);
        *file = -1;
    }
}

std::optional<Json> WorkerProcess::read() {
    while (true) {
        if (auto line = lines_.next()) return line;
        if (!lines_.read_more()) return std::nullopt;
    }
}

void WorkerProcess::go() { send_line(to_, {{"go", true}}); }

void WorkerProcess::signal(int number) {
    const std::scoped_lock lock(alone_);
    if (!code_) ::kill(process_, number);
}
void WorkerProcess::terminate() { signal(SIGTERM); }
void WorkerProcess::kill() { signal(SIGKILL); }

bool WorkerProcess::has_ended() {
    const std::scoped_lock lock(alone_);
    if (code_) return true;
    int status = 0;
    if (::waitpid(process_, &status, WNOHANG) != process_) return false;
    code_ = WIFEXITED(status) ? WEXITSTATUS(status) : -WTERMSIG(status);
    return true;
}

int WorkerProcess::wait(std::chrono::milliseconds longest) {
    const auto until = std::chrono::steady_clock::now() + longest;
    for (bool killed = false; !has_ended();) {
        if (!killed && std::chrono::steady_clock::now() > until) {
            kill();
            killed = true;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    return *code_;
}

Problem WorkerProcess::lost() {
    return {"E-ENGINE",
            std::format("The program that did this work ended by itself, with code {}", wait(kLongestStop)),
            "Start it again. If it happens again, look into engine.log"};
}

}  // namespace matrix::engine
