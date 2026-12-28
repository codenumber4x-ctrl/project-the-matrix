#include "engine/jobs/worker.hpp"

#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <unistd.h>

#include <algorithm>
#include <array>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>

#include "adapters/commands/file_commands.hpp"
#include "engine/jobs/lines.hpp"
#include "engine/jobs/solver_messages.hpp"
#include "engine/process/end_signal.hpp"
#include "engine/process/process.hpp"
#include "engine/study/check.hpp"
#include "engine/study/study.hpp"

namespace matrix::engine {
namespace {

constexpr int kStopped = 128 + SIGTERM;

/// Listens to the engine while the work goes on.
class Listener {
  public:
    ~Listener() { ask_to_end(); }

    /// Waits. Nothing when the work has to end.
    std::optional<Json> next() {
        std::unique_lock lock(alone_);
        news_.wait(lock, [this] { return stopped_ || !lines_.empty(); });
        if (stopped_) return std::nullopt;
        auto line = std::move(lines_.front());
        lines_.pop_front();
        return line;
    }
    [[nodiscard]] const std::atomic<bool>& stopped() const { return stopped_; }

  private:
    void listen(const std::stop_token& work_is_done) {
        while (wait_for_words()) {
            while (auto line = reader_.next()) {
                const std::scoped_lock lock(alone_);
                lines_.push_back(std::move(*line));
            }
            news_.notify_all();
        }
        {
            const std::scoped_lock lock(alone_);
            stopped_ = true;
        }
        news_.notify_all();
        // Again and again, because the work may still be about to start a program.
        while (!work_is_done.stop_requested()) {
            end_programs();
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        }
    }

    /// False when the engine is gone, or when this program is asked to end.
    bool wait_for_words() {
        std::array<pollfd, 2> files{{{STDIN_FILENO, POLLIN, 0}, {asked_to_end_, POLLIN, 0}}};
        while (::poll(files.data(), files.size(), -1) < 0) {
        }
        return files[1].revents == 0 && reader_.read_more();
    }

    int asked_to_end_ = catch_end_signals();
    LineReader reader_{STDIN_FILENO};
    std::mutex alone_;
    std::condition_variable news_;
    std::deque<Json> lines_;
    std::atomic<bool> stopped_ = false;
    std::jthread thread_{
        [this](const std::stop_token& done) { listen(done); }};  // last, for it uses the rest
};

/// Two threads may tell something at once.
class Teller {
  public:
    explicit Teller(int file) : file_(file) {}
    void send(const Json& line) {
        const std::scoped_lock lock(alone_);
        send_line(file_, line);  // when the engine is gone, the listener notices it
    }

  private:
    int file_;
    std::mutex alone_;
};

/// What a library prints by itself goes to the log, and not between our lines.
int take_output() {
    const int ours = ::fcntl(STDOUT_FILENO, F_DUPFD_CLOEXEC, 3);
    ::dup2(STDERR_FILENO, STDOUT_FILENO);
    return ours;
}

void check(const links::StudyOrder& order, Teller& teller) {
    const auto found = check_all(order.study, order.project);
    teller.send(found ? Json{{"found", as_json(found.value())}} : Json{{"error", as_json(found.problem())}});
}

/// Where each step lies in the whole run.
double share_of_run(const std::string& step, double share) {
    struct Part {
        const char* step;
        double start, end;
    };
    constexpr std::array parts{Part{"mesh", 0.0, 0.2}, Part{"fibres", 0.2, 0.25}, Part{"solve", 0.25, 0.95},
                               Part{"save", 0.95, 1.0}};
    const auto* part = std::ranges::find_if(parts, [&](const Part& one) { return one.step == step; });
    return part == parts.end() ? 0.0 : part->start + std::max(share, 0.0) * (part->end - part->start);
}

void run(const Order& asked, Listener& listener, Teller& teller) {
    std::vector<validation::Mistake> mistakes;
    auto prepared = asked.task == "go on" ? prepare_to_go_on(asked.study.folder, mistakes)
                                          : prepare(asked.study, mistakes);
    if (!prepared) {
        teller.send({{"error", as_json(prepared.problem())}, {"mistakes", as_json(mistakes)}});
        return;
    }
    const auto folder = prepared.value().folder;
    teller.send({{"ready", {{"study", prepared.value().reading.study.name}, {"folder", folder.string()}}}});
    if (!listener.next()) return;

    const Tell tell = [&](const std::string& step, double share, const std::string& text) {
        teller.send({{"progress", as_json(links::RunProgress{step, share_of_run(step, share), text})}});
    };
    SolverMessages messages(folder / adapters::Solver::kMessages, tell, prepared.value().solver);
    const auto done = run_study(
        std::move(prepared.value()),
        [&](const std::string& step, double share, const std::string& text) {
            if (step == "save") messages.pass_on();  // the solver has ended, so its last words come first
            tell(step, share, text);
        },
        listener.stopped());
    messages.pass_on();
    if (listener.stopped()) return;
    teller.send(done ? Json{{"done", true}} : Json{{"error", as_json(done.problem())}});
}

}  // namespace

int work() {
    Teller teller(take_output());
    Listener listener;
    commands::add_file_tools();
    const auto line = listener.next();
    if (!line) return kStopped;
    const auto order = order_from_json(*line);
    if (order.task == "check") {
        check(order.study, teller);
    } else {
        run(order, listener, teller);
    }
    return listener.stopped() ? kStopped : 0;
}

}  // namespace matrix::engine
