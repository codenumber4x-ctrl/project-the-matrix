#include "engine/commands/study_commands.hpp"

#include <algorithm>
#include <filesystem>
#include <format>

#include "adapters/contract/mesher.hpp"
#include "adapters/contract/solver.hpp"
#include "core/settings/settings.hpp"
#include "engine/commands/inputs.hpp"
#include "engine/commands/new_study.hpp"
#include "engine/study/check.hpp"

namespace fs = std::filesystem;

namespace matrix::engine {

Outcome<ChosenStudy> choose_study(const Session& session, const std::string& wanted) {
    ChosenStudy chosen;
    std::error_code ignored;
    if (session.is_open()) chosen.project = {session.folder(), session.items()};
    const auto item = session.is_open() ? session.find(wanted) : Outcome<Item>(Problem{});
    if (item && item.value().kind == "study") {
        chosen.file = session.folder() / item.value().file;
        chosen.item = item.value().id;
        return chosen;
    }
    if (fs::is_regular_file(wanted, ignored)) {
        chosen.file = fs::absolute(wanted);
        return chosen;
    }
    return Problem{"E-NOTFOUND", std::format("There is no study \"{}\"", wanted),
                   "Give the name of a study in the project, or a study file"};
}

std::string text_in(const Json& inputs, const char* name) {
    const auto value = inputs.find(name);
    return value != inputs.end() && value->is_string() ? value->get<std::string>() : "";
}

bool flag_in(const Json& inputs, const char* name, bool standard) {
    const auto value = inputs.find(name);
    return value != inputs.end() && value->is_boolean() ? value->get<bool>() : standard;
}

InputInfo optional(std::string name, std::string kind, std::string help, Json standard) {
    return {std::move(name), std::move(kind), std::move(help), false, std::move(standard), {}};
}

namespace {

/// The name of the tool that a setting of the program chooses for new studies.
template <class Job>
Outcome<std::string> tool_from(const std::string& setting,
                               Outcome<std::shared_ptr<const Job>> (*find)(const std::string&)) {
    const auto wanted = settings::value_of(setting);
    const auto name = wanted.is_string() ? wanted.get<std::string>() : "";
    const auto tool = find(name == "automatic" ? "" : name);
    if (!tool) return tool.problem();
    return tool.value()->name();
}

Outcome<Result> do_new(Session& session, const Json& inputs, Progress&) {
    const auto name = text_in(inputs, "name");
    const auto part = session.find(text_in(inputs, "part"));
    if (!part) return part.problem();
    if (part.value().kind != "part") {
        return Problem{"E-INPUT",
                       std::format("\"{}\" is a {}, not a part", part.value().name, part.value().kind),
                       "Choose a part"};
    }
    const auto mesher = tool_from<adapters::Mesher>("mesh.mesher", adapters::find_mesher);
    if (!mesher) return mesher.problem();
    const auto solver = tool_from<adapters::Solver>("solver.tissue", adapters::find_solver);
    if (!solver) return solver.problem();
    NewStudy study{name, part.value(), "", is_muscle(part.value()), mesher.value(), solver.value()};
    if (const auto kind = text_in(inputs, "kind"); !kind.empty()) {
        study.is_muscle = kind == "muscle";
        study.for_parts = kind == "parts";
    }
    if (const auto wanted = text_in(inputs, "mesh"); !wanted.empty()) {
        const auto mesh = session.find(wanted);
        if (!mesh) return mesh.problem();
        study.mesh = mesh.value().id;
    }
    if (!validation::is_file_name(name)) {
        return Problem{"E-INPUT", std::format("\"{}\" cannot be the name of a study", name),
                       "Use letters, digits, - and _, because it is also the name of a file"};
    }
    Item item;
    item.kind = "study";
    item.name = name;
    item.file = std::format("studies/{}.yaml", name);
    item.state = "ok";
    if (std::ranges::any_of(session.items(), [&](const Item& one) { return one.file == item.file; }) ||
        fs::exists(session.folder() / item.file)) {
        return Problem{"E-INPUT", std::format("There is a study \"{}\" already", name), "Give another name"};
    }
    item.id = session.new_id("study");
    if (const auto written = session.write_text(item.file, text_of(study)); !written) return written;
    if (const auto added = session.put(item); !added) return added;
    return Result{{{"item", item.id}, {"file", item.file}}, {}};
}

Outcome<Result> do_check(Session& session, const Json& inputs, Progress&) {
    const auto study = choose_study(session, text_in(inputs, "study"));
    if (!study) return study.problem();
    const auto problems = check_all(study.value().file, study.value().project);
    if (!problems) return problems.problem();
    Result result;
    result.value["ready"] = std::ranges::none_of(problems.value(), &validation::Mistake::stops);
    result.value["problems"] = Json::array();
    for (const auto& one : problems.value()) {
        result.value["problems"].push_back(as_json(one));
        if (!one.stops) result.warnings.push_back(one);
    }
    return result;
}

}  // namespace
}  // namespace matrix::engine

namespace matrix {

void add_study_commands() {
    using namespace engine;
    const InputInfo study{"study", "item", "A study of the project, or a study file", true, nullptr, {}};
    auto kind = optional("kind", "choice",
                         "What the example values are for. Else the tag \"muscle\" of the part decides. "
                         "\"parts\" has no example values, and takes more parts, regions, and steps");
    kind.choices = {"bone", "muscle", "parts"};

    add_command({.name = "NewStudy",
                 .group = kGroup,
                 .label = "New study",
                 .help = "Writes a study file for a part, with example values that can be run at once.",
                 .inputs = {{"name", "text", "Letters, digits, - and _", true, nullptr, {}},
                            {"part", "item", "The part to calculate", true, nullptr, {}},
                            std::move(kind),
                            optional("mesh", "item",
                                     "A finished mesh of the part. Else a new one is made for each run")},
                 .changes_project = true,
                 .command_line = "matrix study new NAME --part PART",
                 .python = "project.add_study(name, part)"},
                do_new);
    add_command({.name = "CheckStudy",
                 .group = kGroup,
                 .label = "Check",
                 .help = "Finds everything that would stop or weaken a study before it runs. Solves nothing.",
                 .inputs = {study},
                 .needs_project = false,
                 .is_long = true,
                 .command_line = "matrix check STUDY",
                 .python = "study.check()"},
                do_check);
    add_setup_commands();
    add_run_commands();
}

}  // namespace matrix
