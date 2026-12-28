#pragma once

#include <condition_variable>

#include "core/files/atomic_write.hpp"
#include "engine/jobs/worker_process.hpp"

namespace matrix::engine {

using links::RunProgress;
using links::RunState;

/// One run. Its state is also in run.json, and what it told in progress.jsonl, both in its folder.
class Job {
  public:
    /// `worker` has said that the study is ready. The job waits until run() is called.
    static Outcome<std::shared_ptr<Job>> make(std::unique_ptr<WorkerProcess> worker, RunState state);

    [[nodiscard]] RunState state() const;
    [[nodiscard]] bool is_over() const { return state().is_over(); }

    void tell(const RunProgress& progress);
    /// Solves the study, and returns when that is over.
    void run();
    /// Returns when all programs of the run have ended.
    void stop();

    struct News {
        std::vector<RunProgress> told;
        bool is_over = false;
    };
    /// What was told after the first `known` entries. Waits a moment for it, and may be empty.
    News watch(std::size_t known);

  private:
    Job(std::unique_ptr<WorkerProcess> worker, RunState state)
        : worker_(std::move(worker)), state_(std::move(state)) {}
    /// Needs the lock, except before anybody else knows the job.
    [[nodiscard]] Outcome<files::Written> save() const;
    void change(std::string state, Problem error = {});
    std::optional<Problem> follow_worker();
    bool begin();

    const std::unique_ptr<WorkerProcess> worker_;
    const std::chrono::steady_clock::time_point made_ = std::chrono::steady_clock::now();
    mutable std::mutex alone_;  ///< for what follows
    std::condition_variable changed_;
    RunState state_;
    std::vector<RunProgress> told_;
    bool has_begun_ = false;
    bool asked_to_stop_ = false;
};

}  // namespace matrix::engine
