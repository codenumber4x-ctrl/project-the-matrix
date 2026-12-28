#pragma once

#include <atomic>
#include <chrono>

#include "engine/jobs/jobs.hpp"
#include "matrix/wire/engine.grpc.pb.h"

namespace matrix::engine {

/// What the window, the command line, and Python may ask of the engine, see engine.proto. Each call has a
/// thread of its own.
class Service final : public wire::Engine::Service {
  public:
    explicit Service(int runs_at_once) : jobs_(runs_at_once) {}

    grpc::Status CheckStudy(grpc::ServerContext* context, const wire::StudyRequest* asked,
                            wire::CheckAnswer* answer) override;
    grpc::Status StartRun(grpc::ServerContext* context, const wire::StudyRequest* asked,
                          wire::RunAnswer* answer) override;
    grpc::Status ResumeRun(grpc::ServerContext* context, const wire::StudyRequest* asked,
                           wire::RunAnswer* answer) override;
    grpc::Status WatchRun(grpc::ServerContext* context, const wire::RunRequest* asked,
                          grpc::ServerWriter<wire::Progress>* writer) override;
    grpc::Status StopRun(grpc::ServerContext* context, const wire::RunRequest* asked,
                         wire::RunAnswer* answer) override;
    grpc::Status ListRuns(grpc::ServerContext* context, const wire::ListRequest* asked,
                          wire::RunList* answer) override;

    /// Nobody asked anything, and nothing ran, for this long.
    [[nodiscard]] bool is_idle_for(std::chrono::duration<double> time) const;
    void end_runs() { jobs_.end(); }

  private:
    /// Starts a worker with this task, and a job when the study is ready.
    grpc::Status start(const char* task, const wire::StudyRequest& asked, wire::RunAnswer& answer);
    /// Counts one call as long as it lives.
    class Call;

    Jobs jobs_;
    std::atomic<int> open_calls_ = 0;
    std::atomic<std::chrono::steady_clock::time_point> last_call_ = std::chrono::steady_clock::now();
};

}  // namespace matrix::engine
