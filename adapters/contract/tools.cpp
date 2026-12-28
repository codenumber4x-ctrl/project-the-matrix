#include "adapters/contract/tools.hpp"

#include <algorithm>
#include <cstdlib>
#include <format>
#include <map>
#include <mutex>

#include "adapters/contract/described.hpp"
#include "adapters/febio/adapter.hpp"
#include "adapters/mitsuba/adapter.hpp"
#include "adapters/paraview/filters.hpp"
#include "core/commands/closest.hpp"
#include "core/files/atomic_write.hpp"
#include "core/files/scratch.hpp"
#include "core/files/yaml.hpp"

namespace matrix::adapters {
namespace {

namespace fs = std::filesystem;

/// A new bundled tool is one more line here.
const std::vector<Tool>& bundled() {
    static const std::vector<Tool> tools{
        febio::make_adapter(),
        std::make_shared<DescribedTool>(
            Description{.card = {.name = "ftetwild",
                                 .does = "makes meshes",
                                 .program = "FloatTetwild_bin",
                                 .get = "pixi run -e tools ftetwild",
                                 .window = {},
                                 .needed = true},
                        .ask_version = {},
                        .ask_options = {"--help"},
                        .options = {},
                        .functions = {{"mesh",
                                       "Fills a surface with four-sided elements. Its own settings and units",
                                       {"--input={source}", "--output={target}", "{settings}"}}}}),
        paraview::make_adapter(),
        mitsuba::make_adapter(),
    };
    return tools;
}

fs::path folder_from(const char* variable, const char* in_home) {
    if (const char* set = std::getenv(variable); set != nullptr && *set == '/')
        return fs::path(set) / "matrix";
    const char* home = std::getenv("HOME");
    return fs::path(home != nullptr ? home : "/tmp") / in_home / "matrix";
}

/// Name and path of every link of the user.
Outcome<Json> read_links() {
    const auto file = user_folder() / "tools.yaml";
    if (!fs::exists(file)) return Json::object();
    const auto text = files::read_all(file);
    if (!text) return text.problem();
    auto links = yaml::read(text.value(), file.string());
    if (links && !links.value().is_object()) return Json::object();
    return links;
}

}  // namespace

fs::path user_folder() { return folder_from("XDG_CONFIG_HOME", ".config"); }
fs::path cache_folder() { return folder_from("XDG_CACHE_HOME", ".cache"); }

fs::path tools_folder() {
    const char* set = std::getenv("MATRIX_TOOLS");
    return set != nullptr && *set != '\0' ? fs::absolute(set) : fs::path(MATRIX_TOOLS_FOLDER);
}

fs::path linked_program(const std::string& name) {
    const auto links = read_links();
    if (!links || !links.value().contains(name) || !links.value()[name].is_string()) return {};
    const fs::path path = links.value()[name].get<std::string>();
    return fs::is_directory(path) ? fs::path() : path;
}

std::vector<Tool> list_tools(std::vector<Problem>* problems) {
    auto tools = bundled();
    const auto links = read_links();
    if (!links) {
        if (problems != nullptr) problems->push_back(links.problem());
        return tools;
    }
    for (const auto& [name, path] : links.value().items()) {
        if (!path.is_string() || !fs::is_directory(path.get<std::string>())) continue;
        const auto described = read_description(path.get<std::string>());
        if (described) {
            tools.push_back(std::make_shared<DescribedTool>(described.value()));
        } else if (problems != nullptr) {
            problems->push_back(described.problem());
        }
    }
    return tools;
}

Outcome<Tool> find_tool(const std::string& name) {
    std::vector<Problem> problems;
    std::vector<std::string> names;
    for (const auto& tool : list_tools(&problems)) {
        if (tool->card().name == name) return tool;
        names.push_back(tool->card().name);
    }
    for (const auto& problem : problems) {
        if (problem.text.find(name) != std::string::npos) return problem;
    }
    return Problem{"E-NOTFOUND", std::format("There is no tool {}{}", name, did_you_mean(name, names)),
                   "See the list with: matrix tool list"};
}

ToolState state_of(const Adapter& tool) {
    const auto path = tool.program();
    if (!path) return {"missing", "", "", path.problem().fix};
    // Some take a second to say their version, so a good answer is kept until the program changes.
    static std::mutex lock;
    static std::map<std::string, std::string> versions;
    std::error_code failed;
    const auto key = std::format("{} {} {}", tool.card().name, path.value().string(),
                                 fs::last_write_time(path.value(), failed).time_since_epoch().count());
    const std::scoped_lock guard(lock);
    const auto kept = versions.find(key);
    const auto version = kept != versions.end() ? Outcome(kept->second) : tool.version();
    if (version) versions[key] = version.value();
    if (!version) return {"broken", "", path.value().string(), version.problem().fix};
    const bool own = !linked_program(tool.card().name).empty();
    return {own ? "own" : "installed", version.value(), path.value().string(), ""};
}

Outcome<Result> link_tool(const std::string& name, const fs::path& path) {
    auto links = read_links();
    if (!links) return links.problem();
    const bool is_bundled =
        std::ranges::any_of(bundled(), [&](const Tool& tool) { return tool->card().name == name; });
    const auto save = [&]() -> Outcome<files::Written> {
        std::error_code failed;
        fs::create_directories(user_folder(), failed);
        return files::write_safely(user_folder() / "tools.yaml", yaml::write(links.value()));
    };
    if (path.empty()) {
        if (links.value().erase(name) == 0) {
            return Problem{"E-NOTFOUND", std::format("{} has no link", name), "Nothing needs to be done"};
        }
        if (const auto saved = save(); !saved) return saved.problem();
        return Result{};
    }
    const auto full = fs::absolute(path);
    if (!fs::exists(full)) {
        return Problem{"E-NOTFOUND", std::format("There is nothing at {}", full.string()), "Check the path"};
    }
    if (fs::is_directory(full)) {
        const auto described = read_description(full);
        if (!described) return described.problem();
        if (is_bundled || described.value().card.name != name) {
            return Problem{
                "E-INPUT",
                std::format("The folder describes {}, not a new tool {}", described.value().card.name, name),
                "Give the name that stands in its plugin.yaml"};
        }
    } else if (!is_bundled) {
        return Problem{"E-INPUT", std::format("There is no bundled tool {}", name),
                       "For a new tool, give a folder with a plugin.yaml that describes it"};
    }
    const Json before = links.value();
    links.value()[name] = full.string();
    if (const auto saved = save(); !saved) return saved.problem();
    const auto tool = find_tool(name);
    const auto state = tool ? state_of(*tool.value()) : ToolState{"broken", "", "", tool.problem().fix};
    if (state.state == "missing" || state.state == "broken") {
        links.value() = before;
        if (const auto saved = save(); !saved) return saved.problem();
        return Problem{"E-VERSION", std::format("{} does not start from {}", name, full.string()),
                       "Give the path of a program that runs on this computer"};
    }
    return Result{
        .value = {{"tool", name}, {"state", state.state}, {"version", state.version}, {"path", state.path}},
        .warnings = {}};
}

Outcome<Json> read_tool_settings(const fs::path& project_folder) {
    const auto file = project_folder / kToolSettings;
    if (!fs::exists(file)) return Json::object();
    const auto text = files::read_all(file);
    if (!text) return text.problem();
    return tool_settings_in(text.value());
}

Outcome<Json> tool_settings_in(const std::string& text) {
    auto settings = yaml::read(text, kToolSettings);
    if (settings && settings.value().is_null()) return Json::object();
    if (settings && !settings.value().is_object()) {
        return Problem{"E-CONFIG", std::format("{} does not list tools", kToolSettings),
                       "Set a value again with: matrix tool set"};
    }
    return settings;
}

}  // namespace matrix::adapters
