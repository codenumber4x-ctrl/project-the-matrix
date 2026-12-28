#include "adapters/commands/tool_commands.hpp"

#include <algorithm>
#include <format>
#include <map>

#include "adapters/catalogue/catalogue.hpp"
#include "adapters/commands/result_inputs.hpp"
#include "core/files/yaml.hpp"
#include "core/manager/shapes.hpp"

namespace matrix {
namespace {

namespace fs = std::filesystem;
using adapters::KnownCatalogue;
using adapters::Tool;
using inputs::maybe;
using inputs::needed;
using inputs::text;

constexpr std::size_t kMostEntries = 200;  // in one answer

std::size_t whole(const Json& inputs, const char* name, std::size_t standard) {
    const auto value = inputs.find(name);
    return value == inputs.end() || !value->is_number()
               ? standard
               : static_cast<std::size_t>(std::max(value->get<long>(), 0L));
}

Json state_as_json(const adapters::Adapter& tool) {
    const auto state = state_of(tool);
    const auto& card = tool.card();
    return {{"name", card.name},        {"state", state.state}, {"needed", card.needed},
            {"version", state.version}, {"path", state.path},   {"does", card.does},
            {"get", card.get},          {"fix", state.fix},     {"has_window", !card.window.empty()}};
}

struct Known {
    Tool tool;
    KnownCatalogue catalogue;
};
Outcome<Known> know(const Json& inputs) {
    const auto tool = adapters::find_tool(text(inputs, "tool"));
    if (!tool) return tool.problem();
    const auto catalogue = adapters::catalogue_of(*tool.value());
    if (!catalogue) return catalogue.problem();
    return Known{tool.value(), catalogue.value()};
}

/// Changed settings of all tools, also those that are not saved yet.
Outcome<Json> all_settings(const Session& session) {
    if (!session.is_open()) return Json::object();
    const auto text = session.text(adapters::kToolSettings);
    if (!text) return text.problem().code == "E-NOTFOUND" ? Outcome<Json>(Json::object()) : text.problem();
    return adapters::tool_settings_in(text.value());
}

Outcome<Json> settings_of_project(const Session& session, const std::string& tool) {
    const auto all = all_settings(session);
    if (!all) return all.problem();
    return all.value().value(tool, Json::object());
}

Outcome<Result> list_tools(Session&, const Json&, Progress&) {
    Result result{.value = {{"tools", Json::array()}}, .warnings = {}};
    for (const auto& tool : adapters::list_tools(&result.warnings)) {
        result.value["tools"].push_back(state_as_json(*tool));
    }
    return result;
}

adapters::Search search_in(const Json& inputs) {
    return {.words = text(inputs, "words"),
            .kind = text(inputs, "kind"),
            .label = text(inputs, "label"),
            .from = whole(inputs, "from", 0),
            .count = std::min(whole(inputs, "count", 50), kMostEntries)};
}

Outcome<Result> describe_tool(Session&, const Json& inputs, Progress&) {
    const auto known = know(inputs);
    if (!known) return known.problem();
    const auto& catalogue = *known.value().catalogue;
    if (const auto name = text(inputs, "feature"); !name.empty()) {
        const auto found = adapters::find_feature(catalogue, name);
        if (!found) return found.problem();
        const auto label = adapters::label_of(catalogue.tool, found.value());
        Json answer{{"tool", catalogue.tool},
                    {"version", catalogue.version},
                    {"label", label.name},
                    {"proof", label.proof}};
        answer.update(found.value());
        return Result{.value = std::move(answer), .warnings = {}};
    }
    std::map<std::string, int> kinds;
    for (const auto& feature : catalogue.features) ++kinds[feature["kind"]];
    Json answer{{"tool", catalogue.tool}, {"version", catalogue.version}, {"kinds", kinds}};
    answer.update(adapters::list_features({known.value().catalogue}, search_in(inputs)));
    return Result{.value = std::move(answer), .warnings = {}};
}

/// Without a tool, it looks in all that are installed.
Outcome<Result> search_tools(Session&, const Json& inputs, Progress&) {
    std::vector<KnownCatalogue> catalogues;
    Result result;
    if (inputs.contains("tool")) {
        const auto known = know(inputs);
        if (!known) return known.problem();
        catalogues.push_back(known.value().catalogue);
    } else {
        for (const auto& tool : adapters::list_tools(&result.warnings)) {
            const auto catalogue = adapters::catalogue_of(*tool);
            if (catalogue) {
                catalogues.push_back(catalogue.value());
            } else {
                result.warnings.push_back(catalogue.problem());
            }
        }
    }
    result.value = adapters::list_features(catalogues, search_in(inputs));
    return result;
}

/// Without a name, all that the project changed.
Outcome<Result> get_option(Session& session, const Json& inputs, Progress&) {
    if (!inputs.contains("name")) {
        const auto tool = adapters::find_tool(text(inputs, "tool"));
        if (!tool) return tool.problem();
        const auto all = settings_of_project(session, text(inputs, "tool"));
        if (!all) return all.problem();
        return Result{.value = {{"options", all.value()}}, .warnings = {}};
    }
    const auto known = know(inputs);
    if (!known) return known.problem();
    const auto found = adapters::find_setting(*known.value().catalogue, text(inputs, "name"));
    if (!found) return found.problem();
    const auto changed = settings_of_project(session, text(inputs, "tool"));
    if (!changed) return changed.problem();
    const auto own = changed.value().find(found.value().name);
    const bool is_changed = own != changed.value().end();
    Json answer = found.value().setting;
    answer["name"] = found.value().name;
    answer["value"] = is_changed ? *own : answer.value("standard", Json());
    answer["changed"] = is_changed;
    return Result{.value = std::move(answer), .warnings = {}};
}

/// Without a value, the tool's own standard value counts again.
Outcome<Result> set_option(Session& session, const Json& inputs, Progress&) {
    const auto known = know(inputs);
    if (!known) return known.problem();
    const auto found = adapters::find_setting(*known.value().catalogue, text(inputs, "name"));
    if (!found) return found.problem();
    const auto& [feature, setting, name] = found.value();
    auto all = all_settings(session);
    if (!all) return all.problem();
    Json& own = all.value()[text(inputs, "tool")];
    Json value = nullptr;
    if (const auto words = text(inputs, "value"); !words.empty()) {
        const auto read = adapters::read_value(setting, words);
        if (!read) return read.problem();
        value = read.value();
        own[name] = value;
    } else if (own.is_object()) {
        own.erase(name);
    }
    if (own.empty()) all.value().erase(text(inputs, "tool"));
    const auto written =
        session.write_text(adapters::kToolSettings, all.value().empty() ? "" : yaml::write(all.value()));
    if (!written) return written.problem();
    return Result{.value = {{"name", name},
                            {"value", value.is_null() ? setting.value("standard", Json()) : value},
                            {"changed", !value.is_null()}},
                  .warnings = {}};
}

/// Changed settings of the project for this function, under the values that were given with the call.
Json with_settings(const Json& changed, const Json& feature, const Json& values) {
    Json all = Json::object();
    const auto start = feature["kind"].get<std::string>() + "/" + feature["name"].get<std::string>() + ".";
    for (const auto& [name, value] : changed.items()) {
        if (name.starts_with(start)) all[name.substr(start.size())] = value;
    }
    all.update(values);
    return all;
}

Outcome<Result> call_tool(Session& session, const Json& inputs, Progress& progress) {
    const auto known = know(inputs);
    if (!known) return known.problem();
    const auto feature = adapters::find_feature(*known.value().catalogue, text(inputs, "function"));
    if (!feature) return feature.problem();
    const Json named = inputs.value("values", Json::object());
    if (const auto wrong = adapters::check_values(feature.value(), named)) return *wrong;
    const auto read = adapters::read_values(feature.value(), named);
    if (!read) return read.problem();
    const Json& given = read.value();
    const auto changed = settings_of_project(session, text(inputs, "tool"));
    if (!changed) return changed.problem();
    adapters::Call call{.function = feature.value()["name"],
                        .values = with_settings(changed.value(), feature.value(), given),
                        .source = text(inputs, "source"),
                        .target = text(inputs, "target")};
    if (!inputs.value("yes", false)) {
        if (const auto asks = feature.value().value("asks", ""); !asks.empty()) {
            return Problem{"E-DECLINED", std::format("{}: {}", call.function, asks), "To go on, add yes"};
        }
        if (!call.target.empty() && fs::exists(call.target)) {
            return Problem{"E-DECLINED", std::format("{} exists already", call.target),
                           "To replace it, add yes"};
        }
    }
    return known.value().tool->call(call, feature.value(), progress);
}

Outcome<Result> run_tool(Session&, const Json& inputs, Progress& progress) {
    const auto tool = adapters::find_tool(text(inputs, "tool"));
    if (!tool) return tool.problem();
    std::vector<std::string> arguments;
    const Json given = inputs.value("arguments", Json::array());
    if (!given.is_array()) return Problem{"E-INPUT", "The arguments are not a list", "Give them one by one"};
    for (const auto& one : given) arguments.push_back(one.is_string() ? one.get<std::string>() : one.dump());
    const auto folder = text(inputs, "folder");
    return tool.value()->run(arguments, folder.empty() ? fs::current_path() : fs::path(folder),
                             adapters::kNoLimit, progress);
}

Outcome<Result> link_tool(Session&, const Json& inputs, Progress&) {
    return adapters::link_tool(text(inputs, "tool"), text(inputs, "path"));
}

Outcome<Result> open_tool(Session&, const Json& inputs, Progress& progress) {
    const auto tool = adapters::find_tool(text(inputs, "tool"));
    if (!tool) return tool.problem();
    return tool.value()->open_window(text(inputs, "file"), progress);
}

Outcome<Result> check_computer(Session& session, const Json& inputs, Progress& progress) {
    auto result = list_tools(session, inputs, progress);
    auto& answer = result.value().value;
    bool ready = true;
    for (const auto& tool : answer["tools"]) {
        const bool usable = tool["state"] == "installed" || tool["state"] == "own";
        ready = ready && (usable || !tool["needed"].get<bool>());
    }
    answer["shapes"] = Json::array();
    const auto folder = manager::anatomy_folder();
    for (const auto& [name, does, get] : manager::shape_sets()) {
        std::error_code failed;
        const bool here = fs::exists(folder / name, failed) && !fs::is_empty(folder / name, failed);
        answer["shapes"].push_back({{"name", name},
                                    {"state", here ? "installed" : "missing"},
                                    {"path", (folder / name).string()},
                                    {"does", does},
                                    {"get", get}});
    }
    std::error_code failed;
    const auto space = fs::space(fs::current_path(), failed);
    answer["free_disk_bytes"] = failed ? Json() : Json(space.available);
    if (!failed && space.available < 2'000'000'000) {
        result.value().warnings.push_back(
            {"E-DISK", "Less than 2 GB of the disk is free", "Free some space"});
    }
    answer["ready"] = ready;
    return result;
}

const InputInfo kTool = needed("tool", "text", "Its name, as in the list of tools");

std::vector<InputInfo> page(std::vector<InputInfo> first) {
    first.push_back(maybe("kind", "text", "Only this kind, such as material or filter"));
    first.push_back(maybe("label", "choice", "Only those that were tested or validated", nullptr,
                          {"Available", "Tested", "Validated"}));
    first.push_back(maybe("from", "whole", "Leave out this many of the first", 0));
    first.push_back(maybe("count", "whole", std::format("How many to list, {} at most", kMostEntries), 50));
    return first;
}

}  // namespace

void add_tool_commands() {
    const std::string group = "Tools, clusters, and plugins";
    add_command({.name = "ListTools",
                 .group = group,
                 .label = "Tools",
                 .help = "Lists the tools and their versions.",
                 .inputs = {},
                 .needs_project = false,
                 .is_long = true,
                 .command_line = "matrix tool list",
                 .python = "mx.tools"},
                list_tools);
    add_command({.name = "DescribeTool",
                 .group = group,
                 .label = "Describe",
                 .help = "Lists what a tool can do, or all settings of one feature.",
                 .inputs = page({kTool, maybe("feature", "text", "Its name, or KIND/NAME")}),
                 .needs_project = false,
                 .is_long = true,
                 .command_line = "matrix tool describe TOOL FEATURE",
                 .python = "mx.tools.TOOL.describe(feature)"},
                describe_tool);
    add_command({.name = "SearchTools",
                 .group = group,
                 .label = "Search",
                 .help = "Finds features of the tools by words in their names and help texts.",
                 .inputs = page({needed("words", "text", "All of them must appear"),
                                 maybe("tool", "text", "Only this tool")}),
                 .needs_project = false,
                 .is_long = true,
                 .command_line = "matrix tool search WORDS",
                 .python = "mx.tools.search(words)"},
                search_tools);
    const InputInfo name = needed("name", "text", "FEATURE.SETTING, such as solver/solid.dtol");
    add_command({.name = "GetOption",
                 .group = group,
                 .label = "Setting",
                 .help = "Shows one setting of a tool, its limits, and whether the project changed it.",
                 .inputs = {kTool, maybe("name", "text", "FEATURE.SETTING. All changed ones if left out")},
                 .needs_project = false,
                 .is_long = true,
                 .command_line = "matrix tool get TOOL NAME",
                 .python = "mx.tools.TOOL.options[name]"},
                get_option);
    add_command(
        {.name = "SetSolverOption",
         .group = "Physics and materials",
         .label = "Change setting",
         .help = "Changes one setting of a tool for all studies of the project.",
         .inputs = {kTool, name, maybe("value", "text", "Leave it out for the standard value of the tool")},
         .changes_project = true,
         .is_long = true,
         .command_line = "matrix tool set TOOL NAME=VALUE",
         .python = "mx.tools.TOOL.options[name] = value"},
        set_option);
    add_command(
        {.name = "CallTool",
         .group = group,
         .label = "Run function",
         .help = "Runs one function of a tool on a file.",
         .inputs = {kTool, needed("function", "text", "Its name, or KIND/NAME"),
                    maybe("values", "table", "Settings, under the tool's own names"),
                    maybe("source", "path", "The file to work on"), maybe("target", "path", "The new file"),
                    maybe("yes", "flag", "Go on where the function would ask first", false)},
         .needs_project = false,
         .is_long = true,
         .command_line = "matrix tool call TOOL FUNCTION",
         .python = "mx.tools.TOOL.call(function, ...)"},
        call_tool);
    add_command({.name = "RunTool",
                 .group = group,
                 .label = "Run program",
                 .help = "Runs a tool with its own arguments.",
                 .inputs = {kTool, maybe("arguments", "table", "As a list, one by one"),
                            maybe("folder", "path", "Where it runs. The current folder if left out")},
                 .needs_project = false,
                 .is_long = true,
                 .command_line = "matrix exec TOOL -- ARGUMENTS",
                 .python = "mx.tools.TOOL.run(...)"},
                run_tool);
    add_command(
        {.name = "LinkTool",
         .group = group,
         .label = "Use own copy",
         .help = "Uses your own copy of a tool, or adds a new tool.",
         .inputs = {kTool, maybe("path", "path",
                                 "The program, or a folder with a plugin.yaml. Leave it out to undo")},
         .needs_project = false,
         .is_long = true,
         .command_line = "matrix tool link TOOL PATH",
         .python = "mx.tools.link(name, path)"},
        link_tool);
    add_command({.name = "OpenTool",
                 .group = group,
                 .label = "Open window",
                 .help = "Opens the tool's own window on a copy of a file.",
                 .inputs = {kTool, maybe("file", "path", "What to open")},
                 .needs_project = false,
                 .is_long = true,
                 .command_line = "matrix tool open TOOL",
                 .python = "mx.tools.TOOL.open(file)"},
                open_tool);
    add_command({.name = "CheckComputer",
                 .group = group,
                 .label = "System check",
                 .help = "Checks the tools, the real shapes, and the free disk space.",
                 .inputs = {},
                 .needs_project = false,
                 .is_long = true,
                 .command_line = "matrix doctor",
                 .python = "mx.doctor()"},
                check_computer);
    add_result_commands();
}

}  // namespace matrix
