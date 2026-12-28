#include "engine/service/service.hpp"

namespace matrix::engine {
namespace {

wire::Problem as_wire(const Problem& problem) {
    wire::Problem sent;
    sent.set_code(problem.code);
    sent.set_text(problem.text);
    sent.set_fix(problem.fix);
    sent.set_level("stop");
    return sent;
}

wire::Problem as_wire(const validation::Mistake& mistake) {
    auto sent = as_wire(static_cast<const Problem&>(mistake));
    sent.set_line(mistake.line);
    sent.set_field(mistake.field);
    sent.set_level(mistake.stops ? "stop" : "warn");
    return sent;
}

wire::RunInfo as_wire(const RunState& run) {
    wire::RunInfo sent;
    sent.set_folder(run.folder.string());
    sent.set_study(run.study);
    sent.set_state(run.state);
    if (!run.error.code.empty()) *sent.mutable_error() = as_wire(run.error);
    return sent;
}

wire::Progress as_wire(const RunProgress& progress) {
    wire::Progress sent;
    sent.set_step(progress.step);
    sent.set_share(progress.share);
    sent.set_text(progress.text);
    return sent;
}

/// A worker with this order, and the tools and the anatomy of the one who asks.
Outcome<std::unique_ptr<WorkerProcess>> start_worker(const char* task, const wire::StudyRequest& asked) {
    const auto items = asked.items().empty() ? Json::array() : Json::parse(asked.items());
    return WorkerProcess::start({.task = task,
                                 .study = {.study = asked.study(),
                                           .folder = asked.folder(),
                                           .project = {asked.project(), validation::items_from_json(items)},
                                           .cores = asked.cores(),
                                           .allow_holes = asked.allow_holes(),
                                           .mesh = asked.mesh()}},
                                {"MATRIX_TOOLS=" + asked.tools(), "MATRIX_ANATOMY=" + asked.anatomy()});
}

grpc::Status unknown_run() { return {grpc::StatusCode::NOT_FOUND, "This engine does not know the run"}; }

}  // namespace

class Service::Call {
  public:
    explicit Call(Service& service) : service_(service) { ++service_.open_calls_; }
    ~Call() {
        service_.last_call_ = std::chrono::steady_clock::now();
        --service_.open_calls_;
    }
    Call(const Call&) = delete;
    Call& operator=(const Call&) = delete;

  private:
    Service& service_;
};

bool Service::is_idle_for(std::chrono::duration<double> time) const {
    return open_calls_ == 0 && !jobs_.are_busy() &&
           std::chrono::steady_clock::now() - last_call_.load() > time;
}

grpc::Status Service::CheckStudy(grpc::ServerContext*, const wire::StudyRequest* asked,
                                 wire::CheckAnswer* answer) {
    const Call call(*this);
    const auto worker = start_worker("check", *asked);
    if (!worker) {
        *answer->mutable_error() = as_wire(worker.problem());
        return grpc::Status::OK;
    }
    const auto line = worker.value()->read();
    if (!line) {
        *answer->mutable_error() = as_wire(worker.value()->lost());
    } else if (line->contains("error")) {
        *answer->mutable_error() = as_wire(problem_from_json(line->at("error")));
    } else {
        for (const auto& one : mistakes_from_json(line->at("found"))) *answer->add_problems() = as_wire(one);
    }
    return grpc::Status::OK;
}

grpc::Status Service::StartRun(grpc::ServerContext*, const wire::StudyRequest* asked,
                               wire::RunAnswer* answer) {
    return start("run", *asked, *answer);
}

grpc::Status Service::ResumeRun(grpc::ServerContext*, const wire::StudyRequest* asked,
                                wire::RunAnswer* answer) {
    return start("go on", *asked, *answer);
}

grpc::Status Service::start(const char* task, const wire::StudyRequest& asked, wire::RunAnswer& answer) {
    const Call call(*this);
    const auto refuse = [&](const Problem& problem) {
        *answer.mutable_error() = as_wire(problem);
        return grpc::Status::OK;
    };
    auto worker = start_worker(task, asked);
    if (!worker) return refuse(worker.problem());
    const auto line = worker.value()->read();
    if (!line) return refuse(worker.value()->lost());
    if (line->contains("error")) {
        for (const auto& one : mistakes_from_json(line->at("mistakes")))
            *answer.add_mistakes() = as_wire(one);
        return refuse(problem_from_json(line->at("error")));
    }
    const auto& ready = line->at("ready");
    const auto job =
        jobs_.start_local(std::move(worker.value()), {.folder = ready.at("folder").get<std::string>(),
                                                      .study = ready.at("study"),
                                                      .state = "waiting",
                                                      .error = {}});
    if (!job) return refuse(job.problem());
    *answer.mutable_run() = as_wire(job.value()->state());
    return grpc::Status::OK;
}

grpc::Status Service::WatchRun(grpc::ServerContext* context, const wire::RunRequest* asked,
                               grpc::ServerWriter<wire::Progress>* writer) {
    const Call call(*this);
    const auto job = jobs_.find(asked->folder());
    if (!job) return unknown_run();
    std::size_t shown = 0;
    while (!context->IsCancelled()) {
        const auto news = job->watch(shown);
        if (news.is_over && news.told.empty()) break;
        for (const auto& one : news.told) writer->Write(as_wire(one));
        if (news.told.empty()) writer->Write({});  // so that a client can leave
        shown += news.told.size();
    }
    wire::Progress end;
    *end.mutable_end() = as_wire(job->state());
    writer->Write(end);
    return grpc::Status::OK;
}

grpc::Status Service::StopRun(grpc::ServerContext*, const wire::RunRequest* asked, wire::RunAnswer* answer) {
    const Call call(*this);
    const auto job = jobs_.find(asked->folder());
    if (!job) return unknown_run();
    job->stop();
    *answer->mutable_run() = as_wire(job->state());
    return grpc::Status::OK;
}

grpc::Status Service::ListRuns(grpc::ServerContext*, const wire::ListRequest*, wire::RunList* answer) {
    const Call call(*this);
    for (const auto& job : jobs_.all()) *answer->add_runs() = as_wire(job->state());
    return grpc::Status::OK;
}

}  // namespace matrix::engine
