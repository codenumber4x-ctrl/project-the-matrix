#pragma once

#include <sys/types.h>

#include <chrono>
#include <memory>
#include <mutex>

#include "engine/jobs/lines.hpp"

namespace matrix::engine {

/// This same program once more, for one check or one run, so that a crash or a stop of it harms nothing else.
/// It ends by itself when the engine is gone.
class WorkerProcess {
  public:
    /// `environment` has entries of the form NAME=value, of the one who asks.
    static Outcome<std::unique_ptr<WorkerProcess>> start(const Order& order,
                                                         std::vector<std::string> environment);
    ~WorkerProcess();
    WorkerProcess(const WorkerProcess&) = delete;
    WorkerProcess& operator=(const WorkerProcess&) = delete;

    /// Waits for its next word. Nothing when it has ended.
    std::optional<Json> read();
    /// Solves the study that it said is ready.
    void go();

    /// The next two may be used from any thread. They ask it to end, with all that it started, or end it.
    void terminate();
    void kill();
    /// Waits until it has ended, or ends it after this time. Gives its exit code, or minus the number of the
    /// signal that ended it.
    int wait(std::chrono::milliseconds longest);
    /// Nothing more is read or sent. A worker that still works then ends.
    void hang_up();

    /// What to say when it ended without an answer.
    Problem lost();

  private:
    WorkerProcess(pid_t process, int to, int from) : process_(process), to_(to), from_(from), lines_(from) {}
    void signal(int number);
    bool has_ended();

    const pid_t process_;
    int to_, from_;
    LineReader lines_;
    std::mutex alone_;  ///< for what follows. After its end the number belongs to somebody else
    std::optional<int> code_;
};

/// A worker that is asked to end gets this long.
inline constexpr std::chrono::seconds kLongestStop{8};

}  // namespace matrix::engine
