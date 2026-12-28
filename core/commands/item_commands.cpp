#include <algorithm>
#include <format>

#include "core/commands/closest.hpp"
#include "core/commands/handlers.hpp"
#include "core/commands/session_state.hpp"
#include "core/files/contains.hpp"
#include "core/materials/material.hpp"

namespace matrix {
namespace {

using project::Model;

/// The field in which a file says its own name.
const char* name_field(const Item& item) { return item.kind == "study" ? "study" : "name"; }

bool has_text(const Model& model, const Item& item) { return model.text(item.file) != nullptr; }

/// A name for people on one line, and only once for each kind.
std::optional<Problem> check_name(const Session& session, const std::string& kind, const std::string& name) {
    const bool has_control = std::ranges::any_of(name, [](unsigned char c) { return c < ' ' || c == 127; });
    if (name.empty() || name.front() == ' ' || name.back() == ' ' || has_control) {
        return Problem{"E-INPUT", std::format("\"{}\" cannot be a name", name), "Give a name on one line"};
    }
    for (const auto& item : session.items()) {
        if (item.kind != kind || item.name != name) continue;
        return Problem{"E-INPUT", std::format("There is a {} called \"{}\" already: {}", kind, name, item.id),
                       "Choose another name"};
    }
    return std::nullopt;
}

/// A free name in the same folder, such as studies/lift_2.yaml.
std::string free_file(const Model& model, const std::string& like, const std::string& name) {
    const auto folder = like.substr(0, like.find_last_of('/') + 1);
    const auto stem = folder + project::file_name_for(name);
    std::string file = stem + ".yaml";
    for (int number = 2; model.text(file) != nullptr; ++number)
        file = std::format("{}_{}.yaml", stem, number);
    return file;
}

Outcome<Result> rename(Session& session, const Json& inputs, Progress&) {
    auto& change = *Inside::of(session).transaction();
    Item item = session.find(inputs.at("item")).value();
    const std::string old_name = item.name, name = inputs.at("name"), old_file = item.file;
    if (name == old_name) return Result{.value = {{"id", item.id}}, .warnings = {}};
    if (const auto problem = check_name(session, item.kind, name)) return *problem;
    std::vector<Problem> notes;
    if (has_text(change.work, item)) {
        std::string text = *change.work.text(old_file);
        const auto content = yaml::read(text, old_file);
        if (!content) return content.problem();
        const Json* own = yaml::find(content.value(), {name_field(item)});
        if (own != nullptr && *own == old_name) {
            const auto changed = yaml::set(text, {name_field(item)}, Json(name));
            if (!changed) return changed.problem();
            text = changed.value();
        }
        if (project::file_name_for(name) != project::file_name_for(old_name)) {
            item.file = free_file(change.work, old_file, name);
            change.work.remove_text(old_file);
            change.files.insert(old_file);
        }
        change.work.set_text(item.file, text);
        change.files.insert(item.file);
    }
    item.name = name;
    if (const auto done = session.put(item); !done) return done;
    for (const auto& entry : std::vector(change.work.entries())) {
        const Item& other = entry->item;
        if (other.id == item.id || other.kind == "material" || !has_text(change.work, other)) continue;
        const std::string text = *change.work.text(other.file);
        const auto changed = project::with_new_name(text, old_name, name);
        if (!changed || changed.value() == text) continue;
        change.work.set_text(other.file, changed.value());
        change.files.insert(other.file);
        notes.push_back(
            {"E-CHECK", std::format("{} uses the new name now", other.file), "There is nothing to do"});
    }
    return Result{.value = {{"id", item.id}, {"file", item.file}}, .warnings = notes};
}

Outcome<Result> duplicate(Session& session, const Json& inputs, Progress&) {
    auto& change = *Inside::of(session).transaction();
    Item item = session.find(inputs.at("item")).value();
    if (project::is_result(item.kind)) {
        return Problem{"E-INPUT", "Results are not copied", "Duplicate the study, and run the copy"};
    }
    std::string name = inputs.value("name", "");
    for (int number = 2; name.empty(); ++number) {
        const auto free = std::format("{}-{}", item.name, number);
        if (!check_name(session, item.kind, free)) name = free;
    }
    if (const auto problem = check_name(session, item.kind, name)) return *problem;
    item.id = session.new_id(item.kind);
    if (has_text(change.work, item)) {
        const std::string old_file = item.file;
        item.file = free_file(change.work, old_file, name);
        auto text = yaml::set(*change.work.text(old_file), {name_field(item)}, Json(name));
        if (!text) return text.problem();
        if (const auto done = session.write_text(item.file, text.value()); !done) return done;
    }
    item.name = name;
    if (const auto done = session.put(item); !done) return done;
    return Result{.value = {{"id", item.id}, {"name", name}}, .warnings = {}};
}

Outcome<Result> suppress(Session& session, const Json& inputs, Progress&) {
    Item item = session.find(inputs.at("item")).value();
    item.suppressed = inputs.at("on");
    return session.put(item);
}

Outcome<Result> tag(Session& session, const Json& inputs, Progress&) {
    Item item = session.find(inputs.at("item")).value();
    item.tags.clear();
    for (const auto& entry : inputs.at("tags")) {
        const std::string tag = entry.is_string() ? entry.get<std::string>() : entry.dump();
        if (!holds(item.tags, tag)) item.tags.push_back(tag);
    }
    return session.put(item);
}

Outcome<Result> add_comment(Session& session, const Json& inputs, Progress&) {
    const auto model = Inside::of(session).model();
    const Json before = model->settings().value("comments", Json::array());
    Json comment = Json::object();
    if (inputs.contains("item")) comment["on"] = inputs.at("item");
    comment["text"] = inputs.at("text");
    if (inputs.contains("time")) comment["time"] = inputs.at("time");
    if (inputs.at("show") == true) comment["show"] = true;
    const auto changed = model->with_setting({"comments", std::format("[{}]", before.size())}, comment);
    if (!changed) return changed.problem();
    static_cast<void>(session.text(project::kProjectFile));
    const auto done = session.write_text(project::kProjectFile, changed.value().project_text());
    if (!done) return done;
    return Result{.value = {{"number", before.size()}}, .warnings = {}};
}

/// The material of this name in the project. One from the library is copied into it first.
Outcome<Item> bring_material(Session& session, const std::string& name) {
    std::vector<std::string> known = materials::library_names();
    for (const auto& item : session.items()) {
        if (item.kind != "material") continue;
        if (item.id == name || item.name == name) return item;
        known.push_back(item.name);
    }
    const auto text = materials::library_text(name);
    if (!text) {
        return Problem{text.problem().code,
                       std::format("There is no material \"{}\"{}", name, did_you_mean(name, known)),
                       text.problem().fix};
    }
    Item item{.id = session.new_id("material"), .kind = "material", .name = name};
    item.file = free_file(Inside::of(session).transaction()->work, "materials/", name);
    if (const auto done = session.write_text(item.file, text.value()); !done) return done.problem();
    if (const auto done = session.put(item); !done) return done.problem();
    return item;
}

Outcome<Result> set_material(Session& session, const Json& inputs, Progress&) {
    Item part = session.find(inputs.at("region")).value();
    if (part.kind != "part") {
        return Problem{"E-INPUT", std::format("{} is a {}, not a part", part.name, part.kind),
                       "Choose a part"};
    }
    const auto material = bring_material(session, inputs.at("material"));
    if (!material) return material.problem();
    part.settings["material"] = material.value().id;
    if (const auto done = session.put(part); !done) return done;
    return Result{.value = {{"id", part.id}, {"material", material.value().id}}, .warnings = {}};
}

/// Each single value with the way to it, so that only its own text is changed.
void flatten(const Json& values, const yaml::Path& path, std::vector<std::pair<yaml::Path, Json>>& result) {
    if (!values.is_object() || values.empty()) {
        result.emplace_back(path, values);
        return;
    }
    for (const auto& [name, value] : values.items()) {
        yaml::Path deeper = path;
        const auto steps = yaml::parse_path(name);
        if (steps) {
            deeper.insert(deeper.end(), steps.value().begin(), steps.value().end());
        } else {
            deeper.push_back(name);
        }
        flatten(value, deeper, result);
    }
}

Outcome<Result> edit_material(Session& session, const Json& inputs, Progress&) {
    const std::string name = inputs.at("material");
    if (!inputs.at("values").is_object()) {
        return Problem{"E-INPUT", "values must be a table",
                       "Give it as name and value, such as density=1900 kg/m^3"};
    }
    auto found = bring_material(session, name);
    if (!found && found.problem().code != "E-NOTFOUND") return found.problem();
    if (!found) {
        // A new one, unless the name is only a slip of the pen.
        if (!closest(name, materials::library_names()).empty()) return found.problem();
        if (const auto problem = check_name(session, "material", name)) return *problem;
        Item item{.id = session.new_id("material"), .kind = "material", .name = name};
        item.file = free_file(Inside::of(session).transaction()->work, "materials/", name);
        const auto text = yaml::write(Json{{"name", name}, {"version", 0}});
        if (const auto done = session.write_text(item.file, text); !done) return done;
        if (const auto done = session.put(item); !done) return done;
        found = item;
    }
    const Item item = found.value();
    std::string text = session.text(item.file).value();
    std::vector<std::pair<yaml::Path, Json>> values;
    flatten(inputs.at("values"), {}, values);
    auto content = yaml::read(text, item.file);
    if (!content) return content.problem();
    for (auto& [path, value] : values) {
        if (value.is_string()) value = yaml::meaning_of(value);  // the same file, however a number was given
        const Json* old = yaml::find(content.value(), path);
        // density=1900 kg/m^3 changes the number, and leaves the source beside it.
        if (old != nullptr && old->is_object() && old->contains("value") && !value.is_structured()) {
            path.emplace_back("value");
        }
        const auto changed = value.is_null() ? yaml::remove(text, path) : yaml::set(text, path, value);
        if (!changed) return changed.problem();
        text = changed.value();
    }
    const Json* version = yaml::find(content.value(), {"version"});
    const long number = version != nullptr && version->is_number_integer() ? version->get<long>() : 0;
    const auto numbered = yaml::set(text, {"version"}, Json(number + 1));
    if (!numbered) return numbered.problem();
    const Json parameters = session.settings().value("parameters", Json::object());
    std::vector<Problem> notes;
    for (const auto& problem :
         materials::check_material(yaml::read(numbered.value(), item.file).value(), parameters)) {
        if (problem.code != "E-CHECK") return problem;
        notes.push_back(problem);
    }
    if (const auto done = session.write_text(item.file, numbered.value()); !done) return done;
    return Result{.value = {{"id", item.id}, {"version", number + 1}}, .warnings = notes};
}

}  // namespace

void add_item_commands() {
    const std::string group = "Project";
    add_command({.name = "RenameItem",
                 .group = group,
                 .label = "Rename",
                 .help = "Gives an item another name, also where studies speak of it",
                 .inputs = {{"item", "item", "Which item"}, {"name", "text", "The new name"}},
                 .changes_project = true,
                 .command_line = "matrix rename ITEM NAME",
                 .python = "item.rename(name)"},
                rename);
    add_command({.name = "DuplicateItem",
                 .group = group,
                 .label = "Duplicate",
                 .help = "Copies an item with its settings. Meshes and results are not copied",
                 .inputs = {{"item", "item", "Which item"}, {"name", "text", "Name of the copy", false}},
                 .changes_project = true,
                 .command_line = "matrix duplicate lift lift-heavy",
                 .python = "item.duplicate(name)"},
                duplicate);
    add_command(
        {.name = "SuppressItem",
         .group = group,
         .label = "Suppress",
         .help = "Leaves an item out of studies without deleting it",
         .inputs = {{"item", "item", "Which item"}, {"on", "flag", "No takes it in again", false, true}},
         .changes_project = true,
         .command_line = "matrix suppress ITEM",
         .python = "item.suppressed = True"},
        suppress);
    add_command({.name = "TagItem",
                 .group = group,
                 .label = "Tags",
                 .help = "Sets the words by which the outline can group and filter an item",
                 .inputs = {{"item", "item", "Which item"},
                            {"tags", "table", "All its tags, such as left, arm. Empty removes them"}},
                 .changes_project = true,
                 .command_line = "matrix tag ITEM left",
                 .python = "item.tags = [...]"},
                tag);
    add_command({.name = "AddComment",
                 .group = group,
                 .label = "Comment",
                 .help = "Adds a note that stays with an item",
                 .inputs = {{"item", "item", "Which item. Left out: the whole project", false},
                            {"text", "text", "The note"},
                            {"time", "time", "The moment of a run that it is about", false},
                            {"show", "flag", "Shows it in the 3D view", false, false}},
                 .changes_project = true,
                 .command_line = "matrix comment ITEM TEXT",
                 .python = "item.comment(text)"},
                add_comment);
    add_command({.name = "SetMaterial",
                 .group = "Physics and materials",
                 .label = "Material",
                 .help = "Gives a part a material of the project or of the library",
                 .inputs = {{"region", "item", "Which part"}, {"material", "text", "Name of the material"}},
                 .changes_project = true,
                 .command_line = "matrix material set PART NAME",
                 .python = "part.material = name"},
                set_material);
    add_command(
        {.name = "EditMaterial",
         .group = "Physics and materials",
         .label = "Material editor",
         .help = "Changes values of a material, or makes a new one. Each change has its own version number",
         .inputs = {{"material", "text", "Name of the material"},
                    {"values", "table", "Values by name, such as density=1900 kg/m^3"}},
         .changes_project = true,
         .command_line = "matrix material edit NAME",
         .python = "mx.Material(...)"},
        edit_material);
}

}  // namespace matrix
