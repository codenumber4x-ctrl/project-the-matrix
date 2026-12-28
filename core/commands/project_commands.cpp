#include "core/commands/project_commands.hpp"

#include <format>

#include "core/commands/handlers.hpp"
#include "core/commands/session_state.hpp"
#include "core/project/parameters.hpp"
#include "core/security/trust.hpp"
#include "core/settings/settings.hpp"
#include "core/units/expression.hpp"

namespace matrix {
namespace {

namespace fs = std::filesystem;
using project::kProjectFile;
using project::Model;

Json values_of(const std::vector<Problem>& problems) {
    Json list = Json::array();
    for (const auto& [code, text, fix] : problems)
        list.push_back({{"code", code}, {"text", text}, {"fix", fix}});
    return list;
}

Outcome<Result> new_project(Session& session, const Json& inputs, Progress&) {
    fs::path folder = inputs.at("path").get<std::string>();
    if (folder.extension() != ".matrix") folder += ".matrix";
    std::error_code failed;
    if (fs::exists(folder, failed) && !fs::is_empty(folder, failed)) {
        return Problem{"E-INPUT", std::format("{} exists already and is not empty", folder.string()),
                       "Choose another name"};
    }
    const std::string name = inputs.value("name", folder.stem().string());
    project::Texts texts;
    if (inputs.contains("start_from")) {
        const fs::path source = inputs.at("start_from").get<std::string>();
        if (!fs::exists(source / kProjectFile)) {
            return Problem{"E-NOTFOUND", std::format("There is no project in {}", source.string()),
                           "Choose a folder that holds a project.yaml"};
        }
        if (const auto copied = project::copy_project(source, folder); !copied) return copied.problem();
        const auto model = Model::read({{kProjectFile, files::read_all(folder / kProjectFile).value()}});
        if (!model) return model.problem();
        const auto renamed = model.value().with_setting({"name"}, Json(name));
        if (!renamed) return renamed.problem();
        texts[kProjectFile] = renamed.value().project_text();
    } else {
        texts = project::first_texts(name).value();
    }
    if (const auto made = project::make_folder(folder); !made) return made.problem();
    if (const auto written = project::write_texts(folder, {}, texts); !written) return written.problem();
    // The history begins with this command, so that a script can make the project again.
    auto all = project::read_texts(folder);
    if (!all) return all.problem();
    Json given = {{"path", folder.string()}, {"name", name}};
    if (inputs.contains("start_from")) given["start_from"] = inputs.at("start_from");
    const Changes changes = compare({}, all.value());
    History history;
    const auto line = history.add_act(
        {.source = Inside::of(session).source, .command = {"NewProject", given}, .changes = changes},
        fingerprints(changes, all.value()), true);
    if (const auto written = files::write_safely(folder / kHistoryFile, line); !written)
        return written.problem();
    std::vector<Problem> notes;
    const bool own_work =
        !inputs.contains("start_from") || is_trusted(inputs.at("start_from").get<std::string>());
    if (own_work) {
        if (const auto trusted = trust_project(folder, true); !trusted) notes.push_back(trusted.problem());
    }
    auto opened = session.open(folder);
    if (opened) opened.value().warnings.insert(opened.value().warnings.end(), notes.begin(), notes.end());
    return opened;
}

Outcome<Result> open_project(Session& session, const Json& inputs, Progress&) {
    fs::path folder = inputs.at("path").get<std::string>();
    if (!fs::exists(folder) && fs::exists(folder.string() + ".matrix")) folder += ".matrix";
    if (folder.filename() == kProjectFile) folder = folder.parent_path();
    if (inputs.contains("autosave")) {
        const auto saves = project::list_autosaves(folder);
        const std::string wanted = inputs.at("autosave");
        const auto found =
            wanted == "latest" ? saves.begin() : std::ranges::find(saves, wanted, &project::Autosave::time);
        if (found == saves.end()) {
            std::string times;
            for (const auto& save : saves) times += (times.empty() ? "" : ", ") + save.time;
            return Problem{"E-NOTFOUND", std::format("There is no automatic save \"{}\"", wanted),
                           times.empty() ? "This project has none" : "Choose latest, or one of: " + times};
        }
        if (session.is_open() && session.folder() == fs::weakly_canonical(folder)) session.close();
        const auto lock = files::Lock::take(folder / ".lock", Inside::of(session).source);
        if (!lock) return lock.problem();
        const auto copy = project::read_texts(found->folder);
        if (!copy) return copy.problem();
        // The project may be damaged, so it is kept as it is beside the copy.
        fs::copy_file(folder / kProjectFile, folder / "project.yaml.before",
                      fs::copy_options::overwrite_existing);
        const auto written = project::write_texts(folder, {}, copy.value());
        if (!written) return written.problem();
    }
    auto opened = session.open(folder);
    if (!opened) return opened;
    if (!is_trusted(folder)) {
        opened.value().warnings.push_back({"E-CHECK",
                                           "This project is not trusted yet, so no code in it can run",
                                           "Trust it with TrustProject"});
    }
    opened.value().value["trusted"] = is_trusted(folder);
    opened.value().value["read_only"] = Inside::of(session).project()->read_only.has_value();
    return opened;
}

Outcome<Result> trust(Session& session, const Json& inputs, Progress&) {
    if (!inputs.contains("path") && !session.is_open()) return kNoProject;
    const fs::path folder =
        inputs.contains("path") ? fs::path(inputs.at("path").get<std::string>()) : session.folder();
    if (!fs::is_directory(folder)) {
        return Problem{"E-NOTFOUND", std::format("There is no folder {}", folder.string()), "Check the name"};
    }
    const bool yes = inputs.at("trusted");
    if (yes && settings::value_of("privacy.new_projects") == "never") {
        return Problem{"E-DECLINED", "Your settings say that no other project may run code",
                       "Change privacy.new_projects to ask"};
    }
    if (const auto done = trust_project(folder, yes); !done) return done.problem();
    return Result{.value = {{"path", folder.string()}, {"trusted", yes}}, .warnings = {}};
}

Outcome<Result> save(Session& session, const Json&, Progress&) {
    auto& state = Inside::of(session);
    const std::lock_guard one_at_a_time(state.change);
    const auto project = state.project();
    if (project->read_only) return *project->read_only;
    if (const auto done = state.save(*project); !done) return done.problem();
    return Result{.value = {{"folder", project->folder.string()}}, .warnings = {}};
}

Outcome<Result> revert(Session& session, const Json&, Progress&) {
    auto& state = Inside::of(session);
    auto* change = state.transaction();
    const auto& history = change->open->history;
    // Without a Save, the state in which the project was opened counts as saved.
    const std::size_t saved = std::max(history.last_save(), change->open->opened_at);
    auto texts = change->work.files();
    if (const auto moved = history.move(texts, history.events().size(), saved); !moved)
        return moved.problem();
    auto model = Model::read(texts);
    if (!model) return model.problem();
    if (texts == change->work.files()) {
        return Result{
            .value = {{"changed", false}},
            .warnings = {{"E-CHECK", "Nothing has changed since the last save", "There is nothing to do"}}};
    }
    change->work = std::move(model.value());
    change->wrote_project_file = change->changed = true;
    change->returns_to = saved;
    // Every item gets the state it had then.
    for (const auto& entry : change->work.entries()) change->items.insert(entry->item.id);
    return Result{.value = {{"changed", true}}, .warnings = {}};
}

/// One field of project.yaml. Null removes it.
Outcome<files::Written> set_field(Session& session, const yaml::Path& path, const Json& value) {
    const auto model = Inside::of(session).model();
    if (value.is_null() && yaml::find(model->settings(), path) == nullptr) return files::Written{};
    const auto changed = model->with_setting(path, value.is_null() ? std::nullopt : std::optional(value));
    if (!changed) return changed.problem();
    static_cast<void>(session.text(kProjectFile));
    if (const auto done = session.write_text(kProjectFile, changed.value().project_text()); !done)
        return done.problem();
    return files::Written{};
}

Outcome<Result> set_project_settings(Session& session, const Json& inputs, Progress&) {
    for (const char* name : {"name", "description", "author", "licence", "solver", "private"}) {
        if (!inputs.contains(name)) continue;
        const Json value = inputs.at(name) == "" ? Json() : inputs.at(name);
        if (const auto done = set_field(session, {name}, value); !done) return done.problem();
    }
    if (inputs.contains("units")) {
        for (const auto& unit : inputs.at("units")) {
            const auto known = units::parse_unit(unit.is_string() ? unit.get<std::string>() : unit.dump());
            if (!known) return known.problem();
        }
        if (const auto done = set_field(session, {"units", "show"}, inputs.at("units")); !done)
            return done.problem();
    }
    const Json others = inputs.value("settings", Json::object());
    if (!others.is_object())
        return Problem{"E-INPUT", "settings must be a table", "Give it as name and value"};
    for (const auto& [name, value] : others.items()) {
        auto checked = value.is_null() ? Outcome<Json>(Json()) : settings::check_value(name, value);
        if (!checked) return checked.problem();
        if (const auto done = set_field(session, {"settings", name}, checked.value()); !done)
            return done.problem();
    }
    return Result{.value = session.settings(), .warnings = {}};
}

Json parameter_info(const Model& model, const std::string& name, const Json& parameters) {
    const Json& fields = parameters.at(name);
    Json info = {{"name", name},
                 {"text", fields.value("value", Json())},
                 {"meaning", fields.value("meaning", Json(""))}};
    const auto value = project::evaluate(name, parameters);
    if (value) {
        info["value"] = value.value().si;
        info["unit"] = units::si_unit(value.value().unit.dimension);
    } else {
        info["problem"] = value.problem().text;
    }
    info["used_in"] = project::where_used(model, name);
    return info;
}

Outcome<Result> set_parameter(Session& session, const Json& inputs, Progress&) {
    std::vector<project::Parameter> wanted;
    if (inputs.contains("table")) {
        auto table = project::load_table(inputs.at("table").get<std::string>());
        if (!table) return table.problem();
        wanted = std::move(table.value());
    } else {
        if (!inputs.contains("name") || !inputs.contains("value")) {
            return Problem{"E-INPUT", "SetParameter needs a name and a value, or a table", "Give both"};
        }
        wanted.push_back({inputs.at("name"), inputs.at("value"), inputs.value("meaning", "")});
    }
    for (const auto& [name, text, meaning] : wanted) {
        if (!units::is_free_name(name)) {
            return Problem{
                "E-INPUT", std::format("\"{}\" cannot be the name of a parameter", name),
                "Use letters, digits, and _, and no name of a unit or a function, such as hand_load"};
        }
        if (yaml::meaning_of(text).is_null()) {
            return Problem{"E-INPUT", std::format("{} has no value", name),
                           "Give a value or a formula, such as 20 N"};
        }
        if (const auto done = set_field(session, {"parameters", name, "value"}, yaml::meaning_of(text));
            !done) {
            return done.problem();
        }
        if (meaning.empty()) continue;
        const auto done = set_field(session, {"parameters", name, "meaning"}, Json(meaning));
        if (!done) return done.problem();
    }
    // All at once, because a table may use a name before it explains it.
    const auto model = Inside::of(session).model();
    const Json parameters = model->settings().at("parameters");
    Json infos = Json::array();
    for (const auto& [name, fields] : parameters.items()) {
        const auto value = project::evaluate(name, parameters);
        if (!value)
            return Problem{value.problem().code, name + ": " + value.problem().text, value.problem().fix};
    }
    for (const auto& parameter : wanted) infos.push_back(parameter_info(*model, parameter.name, parameters));
    return Result{.value = infos.size() == 1 ? infos[0] : Json{{"parameters", infos}}, .warnings = {}};
}

Outcome<Result> show_info(Session& session, const Json&, Progress&) {
    const auto& state = Inside::of(session);
    const auto model = state.model();
    const auto project = state.project();
    const bool saved = [&] {
        const std::shared_lock lock(state.guard);
        return project->saved == model->files();
    }();
    Json items = Json::array();
    for (const auto& item : session.items()) {
        items.push_back({{"id", item.id},
                         {"kind", item.kind},
                         {"name", item.name},
                         {"file", item.file},
                         {"state", item.state},
                         {"note", item.note},
                         {"suppressed", item.suppressed}});
    }
    Json parameters = Json::array();
    const Json written = model->settings().value("parameters", Json::object());
    for (const auto& [name, unused] : written.items())
        parameters.push_back(parameter_info(*model, name, written));
    Json files = Json::array();
    for (const auto& entry : fs::directory_iterator(project->folder)) {
        std::uintmax_t size = entry.is_regular_file() ? entry.file_size() : 0;
        if (entry.is_directory()) {
            for (const auto& file : fs::recursive_directory_iterator(entry.path())) {
                if (file.is_regular_file()) size += file.file_size();
            }
        }
        files.push_back({{"path", entry.path().filename().string()}, {"size", size}});
    }
    Json value = {{"folder", project->folder.string()}, {"trusted", is_trusted(project->folder)}};
    value["read_only"] = project->read_only.has_value();
    value["saved"] = saved;
    value["settings"] = model->settings();
    value["items"] = items;
    value["parameters"] = parameters;
    value["files"] = files;
    value["problems"] = values_of(session.problems());
    return Result{.value = value, .warnings = {}};
}

}  // namespace

void add_project_commands() {
    const std::string group = "Project";
    add_command({.name = "NewProject",
                 .group = group,
                 .label = "New project",
                 .help = "Makes a folder for a new project, and opens it",
                 .inputs = {{"path", "path", "Folder of the project. The ending .matrix is added"},
                            {"name", "text", "Name to show. Left out: the name of the folder", false},
                            {"start_from", "path", "Another project to copy, without its results", false}},
                 .needs_project = false,
                 .command_line = "matrix new NAME",
                 .python = "mx.new(path)"},
                new_project);
    add_command(
        {.name = "OpenProject",
         .group = group,
         .label = "Open project",
         .help = "Opens a project",
         .inputs = {{"path", "path", "Folder of the project"},
                    {"autosave", "text", "Go back to an automatic save first: its time, or latest", false}},
         .needs_project = false,
         .command_line = "matrix FILE",
         .python = "mx.open(path)"},
        open_project);
    add_command({.name = "TrustProject",
                 .group = group,
                 .label = "Trust project",
                 .help = "Lets scripts, equations, and plugins of a project run on this computer",
                 .inputs = {{"path", "path", "Folder. Left out: the open project", false},
                            {"trusted", "flag", "No takes the trust back", false, true}},
                 .needs_project = false,
                 .command_line = "matrix trust PATH",
                 .python = "project.trust()"},
                trust);
    add_command({.name = "SaveProject",
                 .group = group,
                 .label = "Save",
                 .help = "Saves the project, and marks this state for RevertProject",
                 .inputs = {},
                 .command_line = "automatic after each command",
                 .python = "project.save()"},
                save);
    add_command({.name = "RevertProject",
                 .group = group,
                 .label = "Revert to saved",
                 .help = "Goes back to the last saved state. This can be undone",
                 .inputs = {},
                 .changes_project = true,
                 .command_line = "matrix revert",
                 .python = "project.revert()"},
                revert);
    add_command(
        {.name = "SetParameter",
         .group = group,
         .label = "Parameter",
         .help = "Gives a value or a formula a name that can be used in any field",
         .inputs = {{"name", "text", "Name, such as hand_load", false},
                    {"value", "text", "Value or formula, such as 20 N or 2 * hand_load", false},
                    {"meaning", "text", "What it stands for", false},
                    {"table", "path", "CSV file with the columns name, value, unit, and meaning", false}},
         .changes_project = true,
         .command_line = "matrix set hand_load=20N",
         .python = "project.parameters[name] = value"},
        set_parameter);
    add_command(
        {.name = "SetProjectSettings",
         .group = group,
         .label = "Project settings",
         .help = "Changes what is written about the project, and its units and solver",
         .inputs = {{"name", "text", "Name to show", false},
                    {"description", "text", "One sentence about the project. Empty removes it", false},
                    {"author", "text", "Who made it. Empty removes it", false},
                    {"licence", "text", "Licence of this work. Empty removes it", false},
                    {"private", "flag", "Leaves the project out of exports unless asked", false},
                    {"units", "table", "Units on screen, such as mm, N, MPa", false},
                    {"solver", "text", "Solver for tissue in new studies", false},
                    {"settings", "table", "User settings that this project replaces, by name", false}},
         .changes_project = true,
         .command_line = "matrix set project.author=NAME",
         .python = "project.settings.author = ..."},
        set_project_settings);
    add_command({.name = "ShowInfo",
                 .group = group,
                 .label = "Project files",
                 .help = "Shows the items, parameters, files, and problems of the project",
                 .inputs = {},
                 .command_line = "matrix info",
                 .python = "project.info()"},
                show_info);
    add_item_commands();
    add_value_commands();
    add_taking_commands();
    add_history_commands();
    add_setting_commands();
}

}  // namespace matrix
