// SetValue and DeleteItem. Both reach any value by its address, such as lift.steps[1].conditions[2].value
#include <algorithm>
#include <format>

#include "core/commands/closest.hpp"
#include "core/commands/handlers.hpp"
#include "core/commands/session_state.hpp"
#include "core/files/contains.hpp"
#include "core/pictures/picture.hpp"
#include "core/project/parameters.hpp"
#include "core/units/expression.hpp"

namespace matrix {
namespace {

using project::kProjectFile;

/// What an address leads to: a text file of the project, or the settings of an item without one.
struct Target {
    std::string file;  ///< empty for the settings of `item`
    Item item;
    yaml::Path path;
};

Outcome<Target> find_target(const Session& session, const std::string& address, const std::string& name) {
    Target target;
    std::string rest = name;
    const auto accept = [&](const std::string& start) {
        if (start == "project" || start == kProjectFile) {
            target.file = kProjectFile;
            return true;
        }
        const auto item = session.find(start);
        if (item) target.item = item.value();
        const std::string file = item ? item.value().file : start;
        if (session.text(file)) target.file = file;
        return item.ok() || !target.file.empty();
    };
    if (!accept(address)) {
        // The longest beginning that is an item. A name may hold dots itself.
        std::size_t end = address.size();
        while (true) {
            end = end == 0 ? std::string::npos : address.find_last_of(".[", end - 1);
            if (end == std::string::npos || end == 0) return session.find(address).problem();
            if (accept(address.substr(0, end))) break;
        }
        std::string inside = address.substr(address[end] == '.' ? end + 1 : end);
        if (!name.empty()) inside += (name.starts_with('[') ? "" : ".") + name;
        rest = inside;
    }
    if (target.item.settings.contains("link") && !target.file.empty()) {
        return Problem{"E-INPUT", std::format("{} is a link to another project", target.item.name),
                       "Change it there, or take a copy"};
    }
    if (rest.empty()) return target;
    auto path = yaml::parse_path(rest);
    if (!path) return path.problem();
    target.path = std::move(path.value());
    return target;
}

/// Like the old value, a new one is a quantity of the same kind, a number, yes or no, or only text.
Outcome<Json> fitting(const Json& value, const Json& old, const Json& parameters, const std::string& name) {
    if (value.is_array() && old.is_array() && !old.empty()) {
        Json list = Json::array();
        for (const auto& entry : value) {
            auto checked = fitting(entry, old[0], parameters, name);
            if (!checked) return checked;
            list.push_back(std::move(checked.value()));
        }
        return list;
    }
    if (value.is_structured() || value.is_null()) return value;
    const std::string text = value.is_string() ? value.get<std::string>() : value.dump();
    const Json meaning = yaml::meaning_of(text);
    if (old.is_boolean()) {
        if (meaning.is_boolean()) return meaning;
        if (text == "yes" || text == "on") return Json(true);
        if (text == "no" || text == "off") return Json(false);
        return Problem{"E-INPUT", std::format("{} must be yes or no, not \"{}\"", name, text),
                       "Write true or false"};
    }
    const std::string before = old.is_string() ? old.get<std::string>() : old.is_number() ? old.dump() : "";
    if (before.empty()) return meaning;
    const bool like_a_number = holds(std::string_view("0123456789+-.("), before.front());
    const auto was = project::evaluate(before, parameters);
    if (!was || !(like_a_number || !units::names_in(before).empty()))
        return value.is_string() ? value : Json(text);
    const auto now = project::evaluate(text, parameters);
    if (!now) return Problem{now.problem().code, name + ": " + now.problem().text, now.problem().fix};
    if (now.value().unit.dimension != was.value().unit.dimension) {
        return Problem{"E-UNIT",
                       std::format("{} is a {}, so it cannot be \"{}\"", name,
                                   units::name_of(was.value().unit.dimension), text),
                       std::format("Write it like \"{}\"", before)};
    }
    return meaning;
}

/// Refuses a slip of the pen before it becomes a new field.
std::optional<Problem> find_slip(const Json& root, const yaml::Path& path) {
    for (std::size_t depth = 0; depth < path.size(); ++depth) {
        const yaml::Path above(path.begin(), path.begin() + static_cast<long>(depth));
        const Json* parent = yaml::find(root, above);
        if (parent == nullptr) return std::nullopt;
        if (yaml::find(*parent, {path[depth]}) != nullptr || !parent->is_object()) continue;
        std::vector<std::string> known;
        for (const auto& [name, unused] : parent->items()) {
            if (name.size() > 3) known.push_back(name);
        }
        const auto near = closest(path[depth], known);
        if (path[depth].size() < 4 || near.empty()) return std::nullopt;
        return Problem{"E-NOTFOUND",
                       std::format("There is no {}. Did you mean \"{}\"?", yaml::to_text(path), near),
                       "Choose one of the fields that are there"};
    }
    return std::nullopt;
}

std::optional<Problem> check_parameters(const Json& settings) {
    const Json parameters = settings.value("parameters", Json::object());
    for (const auto& [name, unused] : parameters.items()) {
        const auto value = project::evaluate(name, parameters);
        if (!value)
            return Problem{value.problem().code, name + ": " + value.problem().text, value.problem().fix};
    }
    return std::nullopt;
}

/// Kinds of files whose fields are all known here. The user may be in the middle of several changes, so what
/// is wrong is said, but not refused.
std::optional<std::vector<Problem>> check_known(const std::string& file, const std::string& text) {
    if (!file.starts_with("cameras/")) return std::nullopt;
    const auto read = pictures::read_setup(text, file);
    return read ? std::vector<Problem>() : std::vector{read.problem()};
}

Outcome<Result> set_whole_text(Session& session, const std::string& file, const Json& value) {
    if (!value.is_string()) {
        return Problem{"E-INPUT", std::format("The whole text of {} must be text", file),
                       "Name the value to change"};
    }
    if (const auto done = session.write_text(file, value); !done) return done;
    std::vector<Problem> notes;
    const auto content = yaml::read(value, file);
    if (!content) notes.push_back(content.problem());
    if (file == kProjectFile) {
        if (const auto problem = check_parameters(session.settings())) return *problem;
    }
    return Result{.value = {{"file", file}}, .warnings = notes};
}

Outcome<Result> set_value(Session& session, const Json& inputs, Progress&) {
    const std::string address = inputs.at("item"), name = inputs.value("name", "");
    const Json given = inputs.contains("value") ? inputs.at("value") : Json();
    const bool new_file =
        name.empty() && address.ends_with(".yaml") && !session.text(address) &&
        (address.starts_with("studies/") || address.starts_with("materials/") ||
         address.starts_with("devices/") || address.starts_with("cameras/") || address.starts_with("rooms/"));
    if (new_file) return set_whole_text(session, address, given);
    auto found = find_target(session, address, name);
    if (!found) return found.problem();
    Target target = std::move(found.value());
    if (target.path.empty()) {
        if (!target.file.empty()) return set_whole_text(session, target.file, given);
        return Problem{"E-INPUT", "SetValue needs the name of the value",
                       "Write it like lift.steps[0].solver"};
    }
    const std::string& first = target.path.front();
    if (target.file == kProjectFile && (first == "items" || first == "counted" || first == "format")) {
        return Problem{"E-INPUT", std::format("{} cannot be changed by hand", first),
                       "Use the command for the item"};
    }

    std::string text;
    Json root = target.item.settings;
    if (!target.file.empty()) {
        text = session.text(target.file).value();
        auto content = yaml::read(text, target.file);
        if (!content) return content.problem();
        root = std::move(content.value());
    }
    Json value = given;
    if (value.is_string() && !value.get_ref<const std::string&>().empty() &&
        holds(std::string_view("[{"), value.get_ref<const std::string&>().front())) {
        auto list = yaml::read(value, "The value");
        if (!list) return Problem{"E-INPUT", list.problem().text, "Write a list like [0 N, 0 N, -5 N]"};
        value = std::move(list.value());
    }
    if (const auto slip = find_slip(root, target.path)) return *slip;
    const Json* old = yaml::find(root, target.path);
    // density=1900 kg/m^3 changes the number, and leaves the source beside it.
    if (old != nullptr && old->is_object() && old->contains("value") && !value.is_structured()) {
        target.path.emplace_back("value");
        old = yaml::find(root, target.path);
    }
    const Json parameters = session.settings().value("parameters", Json::object());
    auto checked = fitting(value, old != nullptr ? *old : Json(), parameters, yaml::to_text(target.path));
    if (!checked) return checked.problem();
    value = std::move(checked.value());

    Result result{.value = {{"place", yaml::to_text(target.path)}, {"value", value}}, .warnings = {}};
    if (old == nullptr) {
        result.warnings.push_back({"E-CHECK", std::format("{} is a new field", yaml::to_text(target.path)),
                                   "Undo this if the name is wrong"});
    }
    if (target.file.empty()) {
        if (!yaml::put(target.item.settings, target.path, &value)) {
            return Problem{"E-NOTFOUND", std::format("There is no {} here", yaml::to_text(target.path)),
                           "Check the name and the number"};
        }
        if (const auto done = session.put(target.item); !done) return done;
        return result;
    }
    if (target.file == kProjectFile) {
        const auto changed = Inside::of(session).model()->with_setting(target.path, value);
        if (!changed) return changed.problem();
        text = changed.value().project_text();
    } else {
        const auto changed = yaml::set(text, target.path, value);
        if (!changed) return changed.problem();
        text = changed.value();
    }
    if (const auto done = session.write_text(target.file, text); !done) return done;
    if (target.file == kProjectFile) {
        if (const auto problem = check_parameters(session.settings())) return *problem;
    }
    if (auto found = check_known(target.file, text)) result.warnings = std::move(*found);
    return result;
}

Outcome<Result> delete_value(Session& session, Target& target) {
    const Problem gone{"E-NOTFOUND", std::format("There is no {} here", yaml::to_text(target.path)),
                       "Check the name and the number"};
    if (target.file.empty()) {
        if (!yaml::put(target.item.settings, target.path, nullptr)) return gone;
        return session.put(target.item);
    }
    std::string text = session.text(target.file).value();
    if (target.file == kProjectFile) {
        const std::string& first = target.path.front();
        if (first == "items" || first == "counted" || first == "format" || first == "name") {
            return Problem{"E-INPUT", std::format("{} cannot be deleted", first),
                           "Use the command for the item"};
        }
        if (first == "parameters" && target.path.size() == 2) {
            const auto used = project::where_used(*Inside::of(session).model(), target.path.back());
            if (!used.empty()) {
                return Problem{"E-INPUT", std::format("{} is used in {}", target.path.back(), used.front()),
                               "Give a plain value there first"};
            }
        }
        const auto changed = Inside::of(session).model()->with_setting(target.path, std::nullopt);
        if (!changed) return changed.problem();
        text = changed.value().project_text();
    } else {
        const auto changed = yaml::remove(text, target.path);
        if (!changed) return changed.problem();
        text = changed.value();
    }
    if (const auto done = session.write_text(target.file, text); !done) return done;
    if (const auto problem = check_parameters(session.settings())) return *problem;
    return Result{.value = {{"removed", yaml::to_text(target.path)}}, .warnings = {}};
}

Outcome<Result> delete_item(Session& session, const Json& inputs, Progress&) {
    auto target = find_target(session, inputs.at("item"), "");
    if (!target) return target.problem();
    if (!target.value().path.empty()) return delete_value(session, target.value());
    const Item& item = target.value().item;
    if (item.id.empty()) return Problem{"E-INPUT", "The project file cannot be deleted", "Choose an item"};
    const auto users = project::mentioned_by(*Inside::of(session).model(), item);
    auto done = session.remove(item.id);
    if (!done) return done;
    for (const auto& id : users) {
        const auto user = session.find(id);
        if (!user) continue;
        done.value().warnings.push_back({"E-CHECK",
                                         std::format("{} still speaks of {}", user.value().name, item.name),
                                         "Change it there, or undo this"});
    }
    return done;
}

}  // namespace

void add_value_commands() {
    add_command({.name = "SetValue",
                 .group = "Project",
                 .label = "Set value",
                 .help = "Changes one value of an item, and nothing else in its file",
                 .inputs = {{"item", "text", "Item, file, or a whole address such as lift.steps[1].end_time"},
                            {"name", "text",
                             "Place in the item, such as steps[1].end_time. Left out: the whole text of "
                             "a file",
                             false},
                            {"value", "any", "The new value, with its unit"}},
                 .changes_project = true,
                 .command_line = "matrix set ITEM.NAME=VALUE",
                 .python = "item.name = value"},
                set_value);
    add_command(
        {.name = "DeleteItem",
         .group = "Project",
         .label = "Delete",
         .help =
             "Takes an item out of the project, with its meshes and results. Their files stay on the disk",
         .inputs = {{"item", "text", "Item, or one entry of its file, such as lift.steps[0].conditions[2]"}},
         .changes_project = true,
         .command_line = "matrix delete ITEM",
         .python = "item.delete()"},
        delete_item);
}

}  // namespace matrix
