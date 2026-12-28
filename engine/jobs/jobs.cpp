#include "engine/jobs/jobs.hpp"

#include <algorithm>

namespace matrix::engine {

Jobs::Jobs(int at_once) {
    for (int i = 0; i < std::max(at_once, 1); ++i) {
        turns_.emplace_back([this](const std::stop_token& no_more) { take_turns(no_more); });
    }
}

void Jobs::take_turns(const std::stop_token& no_more) {
    while (true) {
        std::unique_lock lock(alone_);
        more_.wait(lock, no_more, [this] { return !waiting_.empty(); });
        if (no_more.stop_requested()) return;
        const auto job = std::move(waiting_.front());
        waiting_.pop_front();
        lock.unlock();
        job->run();
    }
}

Outcome<std::shared_ptr<Job>> Jobs::start_local(std::unique_ptr<WorkerProcess> worker,
                                                const RunState& state) {
    auto made = Job::make(std::move(worker), state);
    if (!made) return made;
    const auto& job = made.value();
    if (are_busy()) job->tell({"wait", 0.0, "Waiting for another run to end"});
    {
        const std::scoped_lock lock(alone_);
        // Another run of the same folder is over, because the folder was empty again.
        std::erase_if(known_, [&](const auto& other) { return other->state().folder == state.folder; });
        known_.push_back(job);
        waiting_.push_back(job);
    }
    more_.notify_one();
    return made;
}

std::vector<std::shared_ptr<Job>> Jobs::all() const {
    const std::scoped_lock lock(alone_);
    return known_;
}

std::shared_ptr<Job> Jobs::find(const std::filesystem::path& folder) const {
    const auto known = all();
    const auto found =
        std::ranges::find_if(known, [&](const auto& job) { return job->state().folder == folder; });
    return found == known.end() ? nullptr : *found;
}

bool Jobs::are_busy() const {
    return std::ranges::any_of(all(), [](const auto& job) { return !job->is_over(); });
}

void Jobs::end() {
    for (auto& turn : turns_) turn.request_stop();  // so that a waiting run does not begin now
    for (const auto& job : all()) job->stop();
}

}  // namespace matrix::engine
