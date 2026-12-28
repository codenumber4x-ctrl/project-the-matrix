#include "core/links/engine_client.hpp"

#include <grpcpp/grpcpp.h>

#include <chrono>
#include <cstdlib>
#include <format>
#include <sstream>
#include <thread>

#include "core/files/atomic_write.hpp"
#include "matrix/wire/engine.grpc.pb.h"

namespace fs = std::filesystem;

namespace matrix::links {
namespace {

using Stub = std::unique_ptr<wire::Engine::Stub>;

/// The same folder always gives the same text, because the engine knows its runs by it.
fs::path full(const fs::path& path) {
    const auto normal = fs::absolute(path).lexically_normal();
    return normal.has_filename() ? normal : normal.parent_path();
}

Stub connect(const fs::path& address) {
    grpc::ChannelArguments options;
    options.SetInt(GRPC_ARG_ENABLE_HTTP_PROXY, 0);
    options.SetMaxReceiveMessageSize(64 << 20);
    return wire::Engine::NewStub(
        grpc::CreateCustomChannel("unix:" + address.string(), grpc::InsecureChannelCredentials(), options));
}

Problem engine_problem(std::string text) {
    const auto address = engine_address();
    const auto log = address ? (address.value().parent_path() / "engine.log").string() : "engine.log";
    return {"E-ENGINE", std::move(text),
            std::format("Run it again. The project is unchanged. If it happens again, look into {}", log)};
}

/// One question and its answer. An engine that ends just now, because nobody needed it, is started again
/// once.
template <class Answer, class Question>
Outcome<Answer> ask(grpc::Status (wire::Engine::Stub::*call)(grpc::ClientContext*, const Question&, Answer*),
                    const Question& question) {
    const auto address = engine_address();
    if (!address) return address.problem();
    for (const bool last : {false, true}) {
        if (auto problem = reach_engine(address.value())) return *problem;
        grpc::ClientContext context;
        Answer answer;
        const auto status = (*connect(address.value()).*call)(&context, question, &answer);
        if (status.ok()) return answer;
        if (last || status.error_code() != grpc::StatusCode::UNAVAILABLE) {
            return engine_problem(std::format("The engine gave no answer: {}", status.error_message()));
        }
    }
    return engine_problem("The engine gave no answer");
}

Problem from_wire(const wire::Problem& problem) { return {problem.code(), problem.text(), problem.fix()}; }

RunState from_wire(const wire::RunInfo& run) {
    return {run.folder(), run.study(), run.state(), from_wire(run.error())};
}

wire::StudyRequest as_wire(const StudyOrder& order) {
    wire::StudyRequest request;
    if (!order.study.empty()) request.set_study(full(order.study).string());
    if (!order.folder.empty()) request.set_folder(full(order.folder).string());
    if (!order.project.folder.empty()) request.set_project(full(order.project.folder).string());
    request.set_items(validation::items_as_json(order.project.items).dump());
    request.set_cores(order.cores);
    request.set_allow_holes(order.allow_holes);
    if (!order.mesh.empty()) request.set_mesh(full(order.mesh).string());
    if (const char* tools = std::getenv("MATRIX_TOOLS"); tools != nullptr && *tools != '\0') {
        request.set_tools(fs::absolute(tools).string());
    }
    request.set_anatomy(validation::anatomy_folder().string());
    return request;
}

/// The number of an engine that is gone may belong to another program by now.
bool is_engine(int process) {
    const auto words = files::read_all(std::format("/proc/{}/cmdline", process));
    return words && words.value().find("matrix-engine") != std::string::npos;
}

/// What a run told, from its folder.
void tell_again(const fs::path& folder, const std::function<void(const RunProgress&)>& tell) {
    const auto text = files::read_all(folder / "progress.jsonl");
    if (!text) return;
    std::istringstream lines(text.value());
    for (std::string line; std::getline(lines, line);) {
        const auto one = Json::parse(line, nullptr, false);
        if (!one.is_object()) continue;  // the last line, if the engine crashed while writing it
        tell({one.value("step", ""), one.value("share", 0.0), one.value("text", "")});
    }
}

/// Goes on after an engine was lost, which needs a moment to be gone.
Outcome<RunState> read_when_over(const fs::path& folder) {
    auto run = read_run(folder);
    for (int i = 0; i < 100 && run && !run.value().is_over(); ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        run = read_run(folder);
    }
    if (run && !run.value().is_over()) {
        return engine_problem("The run belongs to another copy of The Matrix, which still works on it");
    }
    return run;
}

Outcome<RunState> started(const Outcome<wire::RunAnswer>& answer) {
    if (!answer) return answer.problem();
    if (!answer.value().has_error()) return from_wire(answer.value().run());
    auto problem = from_wire(answer.value().error());
    for (const auto& one : answer.value().mistakes()) {
        problem.text +=
            std::format("\n  line {}, {}: {}. {}", one.line(), one.field(), one.text(), one.fix());
    }
    return problem;
}

}  // namespace

Outcome<std::vector<validation::Mistake>> check_study(const StudyOrder& order) {
    const auto answer = ask<wire::CheckAnswer>(&wire::Engine::Stub::CheckStudy, as_wire(order));
    if (!answer) return answer.problem();
    if (answer.value().has_error()) return from_wire(answer.value().error());
    std::vector<validation::Mistake> problems;
    for (const auto& one : answer.value().problems()) {
        problems.push_back({from_wire(one), one.line(), one.field(), one.level() == "stop"});
    }
    return problems;
}

Outcome<RunState> start_run(const StudyOrder& order) {
    return started(ask<wire::RunAnswer>(&wire::Engine::Stub::StartRun, as_wire(order)));
}

Outcome<RunState> resume_run(const fs::path& folder) {
    const auto place = full(folder);
    const auto run = read_run(place);
    if (!run) return run.problem();
    if (!run.value().is_over() || run.value().state == "ok") {
        return Problem{"E-INPUT",
                       std::format("The run is {}", run.value().is_over() ? "finished" : "still at work"),
                       "Only a run that did not reach its end can go on"};
    }
    return started(ask<wire::RunAnswer>(&wire::Engine::Stub::ResumeRun, as_wire({.folder = place})));
}

Outcome<RunState> watch_run(const fs::path& folder, const std::function<void(const RunProgress&)>& tell,
                            const std::atomic<bool>& leave) {
    const auto place = full(folder);
    const auto now = read_run(place);
    if (!now) return now.problem();
    if (now.value().is_over()) {
        tell_again(place, tell);
        return now;
    }
    const auto address = engine_address();
    if (!address) return address.problem();
    if (!engine_answers(address.value())) return read_when_over(place);

    grpc::ClientContext context;
    wire::RunRequest request;
    request.set_folder(place.string());
    const auto stub = connect(address.value());
    const auto stream = stub->WatchRun(&context, request);
    wire::Progress progress;
    while (stream->Read(&progress)) {
        if (progress.has_end()) return from_wire(progress.end());
        if (leave) {
            context.TryCancel();
            return read_run(place);
        }
        if (!progress.step().empty()) tell({progress.step(), progress.share(), progress.text()});
    }
    return read_when_over(place);
}

Outcome<RunState> stop_run(const fs::path& folder) {
    const auto place = full(folder);
    const auto now = read_run(place);
    if (!now || now.value().is_over()) return now;
    wire::RunRequest request;
    request.set_folder(place.string());
    const auto answer = ask<wire::RunAnswer>(&wire::Engine::Stub::StopRun, request);
    if (!answer) return read_when_over(place);
    return from_wire(answer.value().run());
}

Outcome<std::vector<RunState>> list_runs() {
    const auto address = engine_address();
    if (!address) return address.problem();
    std::vector<RunState> runs;
    if (!engine_answers(address.value())) return runs;
    const auto answer = ask<wire::RunList>(&wire::Engine::Stub::ListRuns, wire::ListRequest());
    if (!answer) return answer.problem();
    for (const auto& run : answer.value().runs()) runs.push_back(from_wire(run));
    return runs;
}

Outcome<RunState> read_run(const fs::path& folder) {
    const auto text = files::read_all(folder / "run.json");
    if (!text) {
        return Problem{"E-NOTFOUND", std::format("There is no run in {}", folder.string()),
                       "Choose a folder that holds run.json"};
    }
    auto record = Json::parse(text.value(), nullptr, false);
    if (!record.is_object() || !record.value("state", Json()).is_string()) {
        return Problem{"E-RESULT", std::format("{} is damaged", (folder / "run.json").string()),
                       "Run it again"};
    }
    RunState run{folder, record.value("study", ""), record["state"], {}};
    if (const auto error = record.value("error", Json()); error.is_object()) {
        run.error = {error.value("code", ""), error.value("text", ""), error.value("fix", "")};
    }
    if (run.is_over() || is_engine(record.value("engine", 0))) return run;

    run.state = "failed";
    run.error = engine_problem("The engine stopped before the run ended");
    record["state"] = run.state;
    record["error"] = {{"code", run.error.code}, {"text", run.error.text}, {"fix", run.error.fix}};
    const auto written = files::write_safely(folder / "run.json", record.dump(2) + "\n");
    if (!written) return written.problem();
    return run;
}

}  // namespace matrix::links
