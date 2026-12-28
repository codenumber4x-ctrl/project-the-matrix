#include "core/commands/check_inputs.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <format>

#include "core/commands/closest.hpp"
#include "core/files/contains.hpp"
#include "core/files/yaml.hpp"
#include "core/project/parameters.hpp"
#include "core/units/expression.hpp"

namespace matrix {
namespace {

std::string shown(const Json& value) {
    const auto text = value.dump(-1, ' ', false, Json::error_handler_t::replace);
    return text.size() > 80 ? text.substr(0, 77) + "..." : text;
}

Problem wrong(const InputInfo& input, const Json& value, const std::string& wanted) {
    return {"E-INPUT", std::format("{} must be {}, not {}", input.name, wanted, shown(value)), input.help};
}

Outcome<Json> check_path(const InputInfo& input, const Json& value) {
    if (!value.is_string() || value == "") return wrong(input, value, "a file or folder");
    std::string text = value;
    const char* home = std::getenv("HOME");
    if (home != nullptr && (text == "~" || text.starts_with("~/"))) text = home + text.substr(1);
    // The history has to make sense from any folder.
    text = std::filesystem::absolute(text).lexically_normal().string();
    if (text.size() > 1 && text.ends_with('/')) text.pop_back();
    return Json(text);
}

/// Several values may come as a list, or as text such as "left, arm" from the command line.
Json as_list(const Json& value) {
    if (value.is_array()) return value;
    if (!value.is_string()) return Json::array({value});
    const std::string text = value;
    if (text.starts_with('[')) {
        if (const auto list = yaml::read(text, ""); list && list.value().is_array()) return list.value();
    }
    Json list = Json::array();
    for (std::size_t begin = 0; begin <= text.size();) {
        const auto end = std::min(text.find(',', begin), text.size());
        auto word = text.substr(begin, end - begin);
        word.erase(0, std::min(word.find_first_not_of(' '), word.size()));
        word.erase(word.find_last_not_of(' ') + 1);
        if (!word.empty()) list.push_back(word);
        begin = end + 1;
    }
    return list;
}

/// One file or folder, or a list of them. A name may hold a comma, so it is never taken as a list.
Outcome<Json> check_paths(const InputInfo& input, const Json& value) {
    if (value.is_string() && !value.get_ref<const std::string&>().starts_with('[')) {
        return check_path(input, value);
    }
    Json paths = Json::array();
    for (const auto& entry : as_list(value)) {
        auto path = check_path(input, entry);
        if (!path) return path;
        paths.push_back(std::move(path.value()));
    }
    if (paths.empty()) return wrong(input, value, "a file or folder");
    return paths;
}

Outcome<Json> check_item(const InputInfo& input, const Json& value, const InputContext* project) {
    if (!value.is_string() || value == "") return wrong(input, value, "the name or ID of an item");
    if (project == nullptr) return value;
    const auto item = project->find(value.get<std::string>());
    if (!item) return item.problem();
    return Json(item.value().id);
}

Outcome<Json> check_items(const InputInfo& input, const Json& value, const InputContext* project) {
    Json ids = Json::array();
    for (const auto& entry : as_list(value)) {
        auto id = check_item(input, entry, project);
        if (!id) return id.problem();
        ids.push_back(std::move(id.value()));
    }
    if (ids.empty() && input.required) return wrong(input, value, "at least one item");
    return ids;
}

Outcome<Json> check_table(const InputInfo& input, const Json& value) {
    if (value.is_structured()) return value;
    if (value.is_string() && value.get_ref<const std::string&>().starts_with('{')) {
        const auto fields = yaml::read(value, input.name);
        if (!fields) return wrong(input, value, "a table");
        return fields.value();
    }
    if (!value.is_string()) return wrong(input, value, "a list or a table");
    // From the command line: density=1900 kg/m^3, version=2
    const Json list = as_list(value);
    Json fields = Json::object();
    for (const auto& entry : list) {
        const std::string text = entry.is_string() ? entry.get<std::string>() : entry.dump();
        const auto equals = text.find('=');
        if (equals == std::string::npos || equals == 0) return list;
        fields[text.substr(0, equals)] = yaml::meaning_of(text.substr(equals + 1));
    }
    return fields.empty() ? list : fields;
}

Outcome<Json> check_number(const InputInfo& input, const Json& value, const InputContext* project) {
    if (value.is_number()) return value;
    if (!value.is_string()) return wrong(input, value, "a number");
    const auto number = project::evaluate(value, project != nullptr ? project->parameters : Json::object());
    if (!number)
        return number.problem().code == "E-UNIT" ? number.problem() : wrong(input, value, "a number");
    if (number.value().unit.dimension != units::kNone) return wrong(input, value, "a number without a unit");
    const double si = number.value().si;
    const Json plain = yaml::meaning_of(value);
    return plain.is_number() ? plain : Json(si);
}

Outcome<Json> check_whole(const InputInfo& input, const Json& value, const InputContext* project) {
    const auto number = check_number(input, value, project);
    if (!number) return wrong(input, value, "a whole number");
    const double found = number.value().get<double>();
    if (found != std::round(found) || std::abs(found) > 9e15) return wrong(input, value, "a whole number");
    if (found < 0) return wrong(input, value, "0 or more");  // all of them count something
    return Json(static_cast<std::int64_t>(found));
}

Outcome<Json> check_flag(const InputInfo& input, const Json& value) {
    if (value.is_boolean()) return value;
    if (value.is_string()) {
        for (const char* yes : {"yes", "on", "true"}) {
            if (value == yes) return Json(true);
        }
        for (const char* no : {"no", "off", "false"}) {
            if (value == no) return Json(false);
        }
    }
    return wrong(input, value, "yes or no");
}

Outcome<Json> check_choice(const InputInfo& input, const Json& value) {
    if (value.is_string() && holds(input.choices, value.get<std::string>())) return value;
    std::string all;
    for (const auto& choice : input.choices) all += (all.empty() ? "" : ", ") + choice;
    const auto near = value.is_string() ? did_you_mean(value, input.choices) : "";
    return Problem{"E-INPUT", std::format("{} cannot be {}{}", input.name, shown(value), near),
                   "Choose one of: " + all};
}

Outcome<Json> check_quantity(const InputInfo& input, const units::Dimension& dimension, const Json& value,
                             const InputContext* project) {
    const bool is_list = value.is_string() && value.get_ref<const std::string&>().starts_with('[');
    if (value.is_array() || is_list) {
        Json list = Json::array();
        for (const auto& entry : as_list(value)) {
            auto checked = check_quantity(input, dimension, entry, project);
            if (!checked) return checked;
            list.push_back(std::move(checked.value()));
        }
        return list;
    }
    const std::string text = value.is_string() ? value.get<std::string>() : value.dump();
    const auto found = project::evaluate(text, project != nullptr ? project->parameters : Json::object());
    if (!found)
        return Problem{found.problem().code, input.name + ": " + found.problem().text, found.problem().fix};
    if (found.value().unit.dimension == dimension) {
        if (dimension == units::kTime && found.value().si < 0) {
            return wrong(input, value, "0 s or more");
        }
        if (units::parse_quantity(text, dimension)) return Json(text);
        // Of a formula, the command gets the value, because only the project knows its parameters.
        return Json(std::format("{} {}", found.value().si, units::si_unit(dimension)));
    }
    return Problem{"E-UNIT",
                   std::format("{} must be a {}, and \"{}\" is a {}", input.name, units::name_of(dimension),
                               text, units::name_of(found.value().unit.dimension)),
                   std::format("Give it with a unit such as {}", units::si_unit(dimension))};
}

}  // namespace

Outcome<Json> check_kind(const InputInfo& input, const Json& value, const InputContext* project) {
    const std::string& kind = input.kind;
    if (kind == "text") {
        if (value.is_string()) return value;
        if (value.is_structured()) return wrong(input, value, "text");
        return Json(value.dump());
    }
    if (kind == "path") return check_path(input, value);
    if (kind == "paths") return check_paths(input, value);
    if (kind == "item") return check_item(input, value, project);
    if (kind == "items") return check_items(input, value, project);
    if (kind == "whole") return check_whole(input, value, project);
    if (kind == "number") return check_number(input, value, project);
    if (kind == "flag") return check_flag(input, value);
    if (kind == "choice") return check_choice(input, value);
    if (kind == "table") return check_table(input, value);
    if (const auto dimension = units::dimension_named(kind))
        return check_quantity(input, *dimension, value, project);
    return value;  // a kind of a plugin. Its handler checks it
}

Outcome<Json> check_inputs(const CommandInfo& command, const Json& inputs, const InputContext* project) {
    if (!inputs.is_object() && !inputs.is_null()) {
        return Problem{"E-INPUT", command.name + " needs its inputs by name",
                       "Give each input as name and value"};
    }
    std::vector<std::string> names;
    for (const auto& input : command.inputs) names.push_back(input.name);
    for (const auto& [name, unused] : inputs.items()) {
        if (holds(names, name)) continue;
        std::string all;
        for (const auto& known : names) all += (all.empty() ? "" : ", ") + known;
        return Problem{"E-INPUT",
                       std::format("{} has no input \"{}\"{}", command.name, name, did_you_mean(name, names)),
                       all.empty() ? "It has no inputs" : "Its inputs are: " + all};
    }
    Json checked = Json::object();
    for (const auto& input : command.inputs) {
        if (!inputs.contains(input.name) || inputs.at(input.name).is_null()) {
            if (!input.required) continue;
            return Problem{"E-INPUT", std::format("{} needs {}", command.name, input.name), input.help};
        }
        const Json& given = inputs.at(input.name);
        auto value = check_kind(input, given, project);
        // A command that works without a project also takes a file from anywhere in place of an item.
        if (std::error_code ignored; !value && input.kind == "item" && !command.needs_project &&
                                     given.is_string() &&
                                     std::filesystem::exists(given.get<std::string>(), ignored)) {
            value = check_path(input, given);
        }
        if (!value) return value.problem();
        checked[input.name] = std::move(value.value());
    }
    return checked;
}

Json with_standards(const CommandInfo& command, Json inputs) {
    for (const auto& input : command.inputs) {
        if (!inputs.contains(input.name) && !input.standard.is_null()) inputs[input.name] = input.standard;
    }
    return inputs;
}

}  // namespace matrix
