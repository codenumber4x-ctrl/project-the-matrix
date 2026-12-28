#include <algorithm>
#include <ctime>
#include <format>

#include "core/files/atomic_write.hpp"
#include "core/links/engine_client.hpp"
#include "engine/commands/inputs.hpp"

namespace fs = std::filesystem;

namespace matrix::engine {
namespace {

using links::RunState;

struct ChosenRun {
    fs::path folder;
    std::optional<Item> item;
};

Outcome<ChosenRun> choose_run(const Session& session, const std::string& wanted) {
    const auto item = session.is_open() ? find_run(session, wanted) : Outcome<Item>(Problem{});
    if (item) return ChosenRun{session.folder() / item.value().file, item.value()};
    std::error_code ignored;
    if (fs::is_regular_file(fs::path(wanted) / "run.json", ignored))
        return ChosenRun{fs::absolute(wanted), {}};
    if (session.is_open() && session.find(wanted)) return item.problem();
    return Problem{"E-NOTFOUND", std::format("There is no run \"{}\"", wanted),
                   "Give the name of a run in the project, or its folder"};
}

/// Gives the item of a run its last state. After that it keeps it, because it may be out of date since then.
std::optional<Problem> update_item(Session& session, const RunState& run, Item& item) {
    // A new action would end the chance to redo what was undone. The state can wait for that.
    if (item.state != "running" || !run.is_over() || session.can_redo()) return std::nullopt;
    item.state = run.state == "ok" ? "ok" : "failed";
    item.note = run.error.text;
    const auto done = session.put(item);
    return done ? std::nullopt : std::optional(done.problem());
}

Json as_json(const RunState& run, const std::optional<Item>& item) {
    const auto& error = run.error;
    return {
        {"run", item ? Json(item->id) : Json()},
        {"name", item ? item->name : run.folder.filename().string()},
        {"study", run.study},
        {"state", run.state},
        {"folder", run.folder.string()},
        {"error",
         error.code.empty() ? Json() : Json{{"code", error.code}, {"text", error.text}, {"fix", error.fix}}}};
}

/// A run that failed is an answer too, because its folder and its item stay. The error is then a warning, and
/// in the value.
Result result_of(const RunState& run, const std::optional<Item>& item) {
    Result result{as_json(run, item), {}};
    if (!run.error.code.empty()) result.warnings.push_back(run.error);
    if (run.state != "ok") return result;
    const auto text = files::read_all(run.folder / "summary.json");
    const auto summary = Json::parse(text ? text.value() : "", nullptr, false);
    if (!summary.is_object()) return result;
    result.value["summary"] = summary;
    for (const auto& note : summary.value("warnings", Json::array())) {
        result.warnings.push_back({"NOTE", note.get<std::string>(), ""});
    }
    return result;
}

/// Tells how the run goes until it is over, or until the listener leaves.
Outcome<RunState> follow(const fs::path& folder, Progress& progress) {
    return links::watch_run(
        folder,
        [&](const links::RunProgress& now) {
            if (progress.tell) progress.tell(now.share, now.text);
        },
        progress.stop);
}

/// Beside no project, a folder in runs/ of the current folder.
fs::path new_folder(const fs::path& study) {
    const std::time_t now = std::time(nullptr);
    std::tm local{};
    ::localtime_r(&now, &local);
    char text[32];
    std::strftime(text, sizeof text, "%Y%m%d-%H%M%S", &local);
    return fs::absolute("runs") / std::format("{}-{}", study.stem().string(), text);
}

/// If the caller wants to wait. A cancel then stops the run.
Outcome<Result> wait_for_end(Session& session, const Json& inputs, RunState begun, std::optional<Item>& item,
                             Progress& progress) {
    if (!flag_in(inputs, "wait", true)) return result_of(begun, item);
    auto run = follow(begun.folder, progress);
    if (run && !run.value().is_over() && progress.stop) run = links::stop_run(begun.folder);
    if (!run) return run.problem();
    if (item) {
        if (auto problem = update_item(session, run.value(), *item)) return *problem;
    }
    return result_of(run.value(), item);
}

Outcome<Result> do_run(Session& session, const Json& inputs, Progress& progress) {
    const auto study = choose_study(session, text_in(inputs, "study"));
    if (!study) return study.problem();
    links::StudyOrder order;
    order.study = study.value().file;
    order.project = study.value().project;
    if (const auto cores = inputs.find("cores"); cores != inputs.end() && !cores->is_null()) {
        if (!cores->is_number_integer() || *cores < 1) {
            return Problem{"E-INPUT", std::format("Cores is {}", cores->dump()), "Give 1 or more"};
        }
        order.cores = static_cast<int>(std::min<long>(cores->get<long>(), 1'000'000));
    }
    order.allow_holes = flag_in(inputs, "allow_holes", false);
    order.mesh = text_in(inputs, "mesh");
    const auto wanted = text_in(inputs, "folder");

    std::optional<Item> item;
    if (!study.value().item.empty()) {
        if (!wanted.empty()) {
            return Problem{"E-INPUT", "Runs of a project have their own place, runs/",
                           "Leave the folder out"};
        }
        item.emplace();
        std::error_code ignored;
        do {  // a run that was undone leaves its folder behind
            item->id = session.new_id("run");
        } while (fs::exists(session.folder() / "runs" / item->id, ignored));
        item->kind = "run";
        item->name =
            std::format("{} {}", order.study.stem().string(), item->id.substr(item->id.find('-') + 1));
        item->parent = study.value().item;
        item->file = "runs/" + item->id;
        order.folder = session.folder() / item->file;
    } else {
        order.folder = wanted.empty() ? new_folder(order.study) : fs::absolute(wanted);
    }
    auto run = links::start_run(order);
    if (!run) return run.problem();
    if (item) {
        item->state = "running";
        if (const auto added = session.put(*item); !added) return added;
    }
    return wait_for_end(session, inputs, std::move(run.value()), item, progress);
}

Outcome<Result> do_resume(Session& session, const Json& inputs, Progress& progress) {
    auto chosen = choose_run(session, text_in(inputs, "run"));
    if (!chosen) return chosen.problem();
    auto run = links::resume_run(chosen.value().folder);
    if (!run) return run.problem();
    auto& item = chosen.value().item;
    if (item) {
        item->state = "running";
        item->note.clear();
        if (const auto changed = session.put(*item); !changed) return changed;
    }
    return wait_for_end(session, inputs, std::move(run.value()), item, progress);
}

Outcome<Result> do_stop(Session& session, const Json& inputs, Progress&) {
    auto chosen = choose_run(session, text_in(inputs, "run"));
    if (!chosen) return chosen.problem();
    const auto run = links::stop_run(chosen.value().folder);
    if (!run) return run.problem();
    auto& item = chosen.value().item;
    if (item) {
        if (auto problem = update_item(session, run.value(), *item)) return *problem;
    }
    return Result{as_json(run.value(), item), {}};
}

Outcome<Result> do_watch(Session& session, const Json& inputs, Progress& progress) {
    auto chosen = choose_run(session, text_in(inputs, "run"));
    if (!chosen) return chosen.problem();
    const auto run = follow(chosen.value().folder, progress);
    if (!run) return run.problem();
    auto& item = chosen.value().item;
    if (item) {
        if (auto problem = update_item(session, run.value(), *item)) return *problem;
    }
    return result_of(run.value(), item);
}

Outcome<Result> do_list(Session& session, const Json&, Progress&) {
    Result result;
    auto& runs = result.value["runs"] = Json::array();
    if (!session.is_open()) {
        const auto all = links::list_runs();
        if (!all) return all.problem();
        for (const auto& run : all.value()) runs.push_back(as_json(run, std::nullopt));
        return result;
    }
    for (std::optional<Item> item : session.items()) {
        if (item->kind != "run") continue;
        const auto run = links::read_run(session.folder() / item->file);
        if (run) {
            if (auto problem = update_item(session, run.value(), *item)) return *problem;
            runs.push_back(as_json(run.value(), item));
        } else {
            // Runs may be left out of a copy of the project, because they are large.
            result.warnings.push_back(run.problem());
        }
    }
    return result;
}

}  // namespace

void add_run_commands() {
    const InputInfo study{"study", "item", "A study of the project, or a study file", true, nullptr, {}};
    const InputInfo run{
        "run", "item",  "A run of the project, a study for its last run, or the folder of a run",
        true,  nullptr, {}};
    const auto wait = optional(
        "wait", "flag", "Wait for the end. Cancel then stops the run. Else it goes on by itself", true);
    add_command(
        {.name = "RunStudy",
         .group = kGroup,
         .label = "Run",
         .help =
             "Checks a study, meshes its part, solves it, and keeps the results in a folder of their own.",
         .inputs = {study, optional("cores", "whole", "In place of the number in the study"),
                    optional("allow_holes", "flag", "Run although the shape has holes", false), wait,
                    optional("mesh", "path", "A finished .msh file. Makes the run repeatable"),
                    optional("folder", "path", "New folder, for a study without a project")},
         .needs_project = false,
         .changes_project = true,
         .is_long = true,
         .command_line = "matrix run STUDY",
         .python = "study.run()"},
        do_run);
    add_command({.name = "ResumeRun",
                 .group = kGroup,
                 .label = "Go on",
                 .help = "Goes on with a run that did not reach its end, from the last moment that it saved.",
                 .inputs = {run, wait},
                 .needs_project = false,
                 .changes_project = true,
                 .is_long = true,
                 .command_line = "matrix continue RUN",
                 .python = "run.resume()"},
                do_resume);
    // The next three change the project only when a run has ended since: then its item gets the new state.
    add_command({.name = "StopRun",
                 .group = kGroup,
                 .label = "Stop",
                 .help = "Ends a run and all its programs. What it wrote so far stays.",
                 .inputs = {run},
                 .needs_project = false,
                 .changes_project = true,
                 .is_update = true,
                 .is_long = true,
                 .command_line = "matrix stop RUN",
                 .python = "run.stop()"},
                do_stop);
    add_command(
        {.name = "WatchRun",
         .group = kGroup,
         .label = "Watch",
         .help = "Shows how a run goes, from its beginning to its end. Leaving does not stop the run.",
         .inputs = {run},
         .needs_project = false,
         .changes_project = true,
         .is_update = true,
         .is_long = true,
         .command_line = "matrix watch RUN",
         .python = "run.watch()"},
        do_watch);
    add_command(
        {.name = "ListRuns",
         .group = kGroup,
         .label = "Runs",
         .help = "Lists the runs of the project with their states. Without a project, those of the engine.",
         .inputs = {},
         .needs_project = false,
         .changes_project = true,
         .is_update = true,
         .command_line = "matrix status",
         .python = "project.runs"},
        do_list);
}

}  // namespace matrix::engine
