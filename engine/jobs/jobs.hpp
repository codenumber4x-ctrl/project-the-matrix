#pragma once

#include <deque>
#include <thread>

#include "engine/jobs/job.hpp"

namespace matrix::engine {

/// All runs of this engine. They wait for each other, and begin in the order in which they came.
class Jobs {
  public:
    explicit Jobs(int at_once);
    ~Jobs() { end(); }
    Jobs(const Jobs&) = delete;
    Jobs& operator=(const Jobs&) = delete;

    Outcome<std::shared_ptr<Job>> start_local(std::unique_ptr<WorkerProcess> worker, const RunState& state);
    /// Null if this engine does not know the run.
    [[nodiscard]] std::shared_ptr<Job> find(const std::filesystem::path& folder) const;
    [[nodiscard]] std::vector<std::shared_ptr<Job>> all() const;
    [[nodiscard]] bool are_busy() const;
    /// Stops all runs.
    void end();

  private:
    void take_turns(const std::stop_token& no_more);

    mutable std::mutex alone_;
    std::condition_variable_any more_;
    std::vector<std::shared_ptr<Job>> known_;
    std::deque<std::shared_ptr<Job>> waiting_;
    std::vector<std::jthread> turns_;  ///< one for each run at the same time
};

}  // namespace matrix::engine
