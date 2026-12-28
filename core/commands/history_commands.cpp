#include <format>
#include <limits>

#include "core/commands/handlers.hpp"
#include "core/commands/session_state.hpp"

namespace matrix {
namespace {

Json to_json(const ChangeSet& change) {
    Json files = Json::object();
    for (const auto* side : {&change.before, &change.after}) {
        for (const auto& [name, text] : *side)
            files[name][side == &change.before ? "before" : "after"] = text;
    }
    return files;
}

/// The texts as they were right after an action.
Outcome<project::Texts> texts_after(const OpenProject& project, long number) {
    const auto& events = project.history.events();
    for (std::size_t i = 0; i < events.size(); ++i) {
        if (events[i].kind != History::Event::act || events[i].numbers.front() != number) continue;
        auto texts = project.model->files();
        const auto moved = project.history.move(texts, events.size(), i + 1);
        if (!moved) return moved.problem();
        return texts;
    }
    return Problem{"E-NOTFOUND", std::format("There is no action {}", number),
                   "Choose a number from the history"};
}

Outcome<Result> show_history(Session& session, const Json& inputs, Progress&) {
    const auto& state = Inside::of(session);
    const auto project = state.project();
    const long first = inputs.value("first", 1L),
               last = inputs.value("last", std::numeric_limits<long>::max());
    const std::shared_lock lock(state.guard);
    if (inputs.at("as_python") == true) {
        return Result{.value = {{"python", project->history.as_python(first, last)}}, .warnings = {}};
    }
    if (inputs.at("compare") == true) {
        const long newest = project->history.next_number() - 1;
        const auto a = texts_after(*project, first);
        if (!a) return a.problem();
        const auto b = texts_after(*project, std::min(last, newest));
        if (!b) return b.problem();
        ChangeSet change;
        for (const auto& [name, file] : compare(a.value(), b.value())) {
            for (const auto& hunk : file.hunks) {
                if (file.existed) change.before[name] += hunk.before;
                if (file.exists) change.after[name] += hunk.after;
            }
        }
        return Result{.value = {{"files", to_json(change)}}, .warnings = {}};
    }
    Json lines = Json::array();
    for (const auto& line : project->history.lines()) {
        if (line.number < first || line.number > last) continue;
        lines.push_back({{"number", line.number},
                         {"time", line.time},
                         {"source", line.source},
                         {"command", line.command.name},
                         {"inputs", line.command.inputs},
                         {"undone", line.undone},
                         {"files", to_json(line.change)}});
    }
    return Result{.value = {{"lines", lines}}, .warnings = {}};
}

}  // namespace

void add_history_commands() {
    const std::string group = "Project";
    const std::vector<InputInfo> steps = {{"steps", "whole", "How many actions", false, 1}};
    add_command(
        {.name = "Undo",
         .group = group,
         .label = "Undo",
         .help = "Takes the last actions back",
         .inputs = steps,
         .command_line = "matrix undo 3",
         .python = "project.undo(3)"},
        [](Session& session, const Json& inputs, Progress&) { return session.undo(inputs.at("steps")); });
    add_command(
        {.name = "Redo",
         .group = group,
         .label = "Redo",
         .help = "Does actions again that were taken back",
         .inputs = steps,
         .command_line = "matrix redo 3",
         .python = "project.redo(3)"},
        [](Session& session, const Json& inputs, Progress&) { return session.redo(inputs.at("steps")); });
    add_command({.name = "ShowHistory",
                 .group = group,
                 .label = "History",
                 .help = "Shows what was done, when, and from where",
                 .inputs = {{"first", "whole", "Number of the first action to show", false},
                            {"last", "whole", "Number of the last one", false},
                            {"as_python", "flag", "Writes the actions as a script instead", false, false},
                            {"compare", "flag",
                             "Shows what differs between the state after the first and after the "
                             "last action",
                             false, false}},
                 .command_line = "matrix history --as-python",
                 .python = "project.history()"},
                show_history);
}

}  // namespace matrix
