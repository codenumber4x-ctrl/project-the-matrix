#include "core/settings/settings.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <format>
#include <mutex>
#include <sstream>

#include "core/commands/check_inputs.hpp"
#include "core/commands/closest.hpp"
#include "core/files/atomic_write.hpp"
#include "core/files/contains.hpp"
#include "core/files/yaml.hpp"

namespace matrix::settings {
namespace {

std::filesystem::path place(const char* variable, const char* below_home) {
    const char* set = std::getenv(variable);
    if (set != nullptr && *set == '/') return std::filesystem::path(set) / "matrix";
    const char* home = std::getenv("HOME");
    return std::filesystem::path(home != nullptr ? home : "/tmp") / below_home / "matrix";
}

std::filesystem::path settings_file() { return config_folder() / "settings.yaml"; }

bool belongs_to_window(const std::string& name) { return name.starts_with("window.") && name.size() > 7; }

const SettingInfo* find_info(const std::string& name) {
    const auto& all = list_settings();
    const auto found = std::ranges::find(all, name, &SettingInfo::name);
    return found == all.end() ? nullptr : &*found;
}

Problem unknown(const std::string& name) {
    std::vector<std::string> names;
    for (const auto& info : list_settings()) names.push_back(info.name);
    return {"E-NOTFOUND", std::format("There is no setting \"{}\"{}", name, did_you_mean(name, names)),
            "Choose from the list of settings"};
}

/// Values by name, in the order of the names, so that the same choices always give the same file.
Outcome<Json> read_file(const std::filesystem::path& path) {
    if (!std::filesystem::exists(path)) return Json::object();
    const auto text = files::read_all(path);
    if (!text) return text.problem();
    auto values = yaml::read(text.value(), path.string());
    if (!values) return values.problem();
    if (values.value().is_null()) return Json::object();
    if (values.value().is_object()) return values;
    return Problem{"E-CONFIG", std::format("{} does not hold settings", path.string()),
                   "Remove or correct it"};
}

Outcome<files::Written> save_file(const std::filesystem::path& path, const Json& values) {
    std::error_code ignored;  // the write tells what is wrong
    std::filesystem::create_directories(path.parent_path(), ignored);
    const nlohmann::json sorted = values;
    return files::write_safely(path, sorted.empty() ? "{}\n" : yaml::write(Json(sorted)));
}

std::string small(std::string text) {
    std::ranges::transform(text, text.begin(),
                           [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return text;
}

}  // namespace

const std::vector<SettingInfo>& list_settings() {
    static const std::vector<SettingInfo> all = {
        {"appearance.theme",
         "Appearance",
         "Colours of the window",
         "choice",
         "dark",
         {"dark", "light", "system"}},
        {"appearance.text_size", "Appearance", "Size of all text, in percent", "number", 100, {}},
        {"saving.mode",
         "Files and saving",
         "Save after every change, or only on request. Both ways keep automatic copies",
         "choice",
         "automatic",
         {"automatic", "on_request"}},
        {"saving.copy_every", "Files and saving", "Minutes between two automatic copies", "number", 2, {}},
        {"saving.keep_copies",
         "Files and saving",
         "Days for which automatic copies are kept",
         "number",
         30,
         {}},
        {"saving.before_run",
         "Files and saving",
         "Save before long work, when saving is on request",
         "flag",
         true,
         {}},
        {"units.show",
         "Units",
         "Units on screen. Files always hold the unit beside the value",
         "table",
         {"mm", "N", "MPa"},
         {}},
        {"computing.cores", "Computing", "Cores for one study. 0: all but one", "number", 0, {}},
        {"privacy.trusted_folders",
         "Privacy and safety",
         "Projects in these folders may run their own code",
         "table",
         Json::array(),
         {}},
        {"privacy.new_projects",
         "Privacy and safety",
         "What a project from someone else may do with its code",
         "choice",
         "ask",
         {"ask", "never"}},
        {"logs.detail",
         "Logs",
         "How much is written",
         "choice",
         "normal",
         {"faults", "normal", "everything"}},
        {"logs.keep", "Logs", "Days for which logs are kept", "number", 30, {}},
        {"logs.size", "Logs", "Largest size of all logs, in MB", "number", 500, {}},
        {"solver.tissue", "Mesh and physics", "Solver for tissue in new projects", "text", "febio", {}},
        {"solver.flow",
         "Mesh and physics",
         "Solver for air and water in new projects",
         "text",
         "automatic",
         {}},
        {"mesh.mesher", "Mesh and physics", "Mesher for new projects", "text", "automatic", {}},
    };
    return all;
}

std::filesystem::path config_folder() { return place("XDG_CONFIG_HOME", ".config"); }
std::filesystem::path state_folder() { return place("XDG_STATE_HOME", ".local/state"); }

Outcome<Json> check_value(const std::string& name, const Json& value) {
    if (belongs_to_window(name)) return value;
    const auto* info = find_info(name);
    if (info == nullptr) return unknown(name);
    return check_kind(
        InputInfo{.name = name, .kind = info->kind, .help = info->help, .choices = info->choices}, value,
        nullptr);
}

Outcome<Setting> read_setting(const std::string& name, const Levels& levels) {
    const auto* info = find_info(name);
    if (info == nullptr && !belongs_to_window(name)) return unknown(name);
    const auto user = read_file(settings_file());
    if (!user) return user.problem();
    Setting result{info != nullptr ? info->standard : Json(), "default"};
    for (const auto& [level, values] : {std::pair<const char*, const Json&>{"user", user.value()},
                                        {"project", levels.project},
                                        {"study", levels.study},
                                        {"command line", levels.command_line}}) {
        if (values.is_object() && values.contains(name)) result = {values.at(name), level};
    }
    if (result.level == "default") return result;
    auto checked = check_value(name, result.value);
    if (!checked) return checked.problem();
    result.value = std::move(checked.value());
    return result;
}

Json value_of(const std::string& name) {
    if (const auto found = read_setting(name)) return found.value().value;
    const auto* info = find_info(name);
    return info != nullptr ? info->standard : Json();
}

Outcome<Setting> write_setting(const std::string& name, const Json& value) {
    static std::mutex one_at_a_time;
    const std::lock_guard guard(one_at_a_time);
    auto values = read_file(settings_file());
    if (!values) return values.problem();
    if (value.is_null()) {
        if (find_info(name) == nullptr && !values.value().contains(name)) return unknown(name);
        values.value().erase(name);
    } else {
        auto checked = check_value(name, value);
        if (!checked) return checked.problem();
        values.value()[name] = std::move(checked.value());
    }
    if (const auto saved = save_file(settings_file(), values.value()); !saved) return saved.problem();
    if (find_info(name) == nullptr) return Setting{value, value.is_null() ? "default" : "user"};
    return read_setting(name);
}

Outcome<Setting> reset_setting(const std::string& name) { return write_setting(name, nullptr); }

Outcome<Json> combined(const Levels& levels) {
    Json all = Json::object();
    for (const auto& info : list_settings()) {
        auto setting = read_setting(info.name, levels);
        if (!setting) return setting.problem();
        all[info.name] = std::move(setting.value().value);
    }
    return all;
}

Outcome<Json> changed_settings() {
    auto values = read_file(settings_file());
    if (!values) return values.problem();
    Json changed = Json::object();
    for (const auto& [name, value] : values.value().items()) {
        const auto* info = find_info(name);
        if (info == nullptr || info->standard != value) changed[name] = value;
    }
    return changed;
}

std::vector<SettingInfo> search_settings(const std::string& words) {
    std::vector<SettingInfo> found;
    std::vector<std::string> wanted;
    std::istringstream stream(small(words));
    for (std::string word; stream >> word;) wanted.push_back(word);
    for (const auto& info : list_settings()) {
        const std::string text = small(info.name + " " + info.page + " " + info.help);
        if (std::ranges::all_of(wanted, [&](const auto& word) { return contains(text, word); }))
            found.push_back(info);
    }
    return found;
}

Outcome<Json> export_settings(const std::filesystem::path& path) {
    auto values = changed_settings();
    if (!values) return values.problem();
    values.value().erase("privacy.trusted_folders");
    if (const auto saved = save_file(path, values.value()); !saved) return saved.problem();
    return values;
}

Outcome<std::vector<Problem>> import_settings(const std::filesystem::path& path) {
    if (!std::filesystem::exists(path)) {
        return Problem{"E-READ", std::format("{} cannot be opened", path.string()),
                       "Check the name and the folder"};
    }
    const auto values = read_file(path);
    if (!values) return values.problem();
    std::vector<Problem> left_out;
    for (const auto& [name, value] : values.value().items()) {
        if (name == "privacy.trusted_folders") {
            left_out.push_back({"E-CONFIG", "The list of trusted folders was not taken over",
                                "Trust each project on this computer yourself"});
        } else if (const auto written = write_setting(name, value); !written) {
            left_out.push_back(written.problem());
        }
    }
    return left_out;
}

}  // namespace matrix::settings
