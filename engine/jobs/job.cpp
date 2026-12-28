#include "engine/jobs/job.hpp"

#include <unistd.h>

#include <cmath>
#include <fstream>

#include "core/files/atomic_write.hpp"

namespace matrix::engine {

Outcome<std::shared_ptr<Job>> Job::make(std::unique_ptr<WorkerProcess> worker, RunState state) {
    std::shared_ptr<Job> job(new Job(std::move(worker), std::move(state)));
    if (const auto saved = job->save(); !saved) return saved.problem();
    return job;
}

RunState Job::state() const {
    const std::scoped_lock lock(alone_);
    return state_;
}

Outcome<files::Written> Job::save() const {
    const Json record{{"format", 1},
                      {"study", state_.study},
                      {"state", state_.state},
                      {"engine", ::getpid()},
                      {"error", state_.error.code.empty() ? Json() : as_json(state_.error)}};
    return files::write_safely(state_.folder / "run.json", record.dump(2) + "\n");
}

void Job::change(std::string state, Problem error) {
    const std::scoped_lock lock(alone_);
    state_.state = std::move(state);
    state_.error = std::move(error);
    if (const auto saved = save(); !saved) {  // the disk is full, for example
        state_.state = "failed";
        if (state_.error.code.empty()) state_.error = saved.problem();
    }
    changed_.notify_all();
}

void Job::tell(const RunProgress& progress) {
    {
        const std::scoped_lock lock(alone_);
        told_.push_back(progress);
        changed_.notify_all();
    }
    const std::chrono::duration<double> time = std::chrono::steady_clock::now() - made_;
    Json line{{"time_s", std::round(100.0 * time.count()) / 100.0}};
    line.update(as_json(progress));
    // A full disk stops the run at a place that matters more.
    std::ofstream(state_.folder / "progress.jsonl", std::ios::app) << line.dump() + "\n";
}

bool Job::begin() {
    const std::scoped_lock lock(alone_);
    has_begun_ = !asked_to_stop_;
    return has_begun_;
}

std::optional<Problem> Job::follow_worker() {
    worker_->go();
    while (const auto line = worker_->read()) {
        if (const auto told = line->find("progress"); told != line->end()) {
            tell({told->at("step"), told->at("share"), told->at("text")});
        } else if (const auto error = line->find("error"); error != line->end()) {
            return problem_from_json(*error);
        } else {
            return std::nullopt;
        }
    }
    return worker_->lost();
}

void Job::run() {
    if (!begin()) return;
    change("running");
    const auto error = follow_worker();
    worker_->wait(kLongestStop);
    worker_->hang_up();
    const bool asked = [&] {
        const std::scoped_lock lock(alone_);
        return asked_to_stop_;
    }();
    if (!error) return change("ok");
    if (asked) return change("stopped", {"E-TOOL", "The run was stopped", "Run it again"});
    change("failed", *error);
}

void Job::stop() {
    bool has_begun = false;
    {
        const std::scoped_lock lock(alone_);
        if (state_.is_over()) return;
        asked_to_stop_ = true;
        has_begun = has_begun_;
    }
    worker_->terminate();
    if (!has_begun) {
        worker_->wait(kLongestStop);
        worker_->hang_up();
        return change("stopped", {"E-TOOL", "The run was stopped before it began", "Run it again"});
    }
    std::unique_lock lock(alone_);
    const auto over = [this] { return state_.is_over(); };
    if (changed_.wait_for(lock, kLongestStop, over)) return;
    worker_->kill();
    changed_.wait(lock, over);
}

Job::News Job::watch(std::size_t known) {
    std::unique_lock lock(alone_);
    changed_.wait_for(lock, std::chrono::milliseconds(250),
                      [&] { return told_.size() > known || state_.is_over(); });
    return {{told_.begin() + static_cast<std::ptrdiff_t>(known), told_.end()}, state_.is_over()};
}

}  // namespace matrix::engine
