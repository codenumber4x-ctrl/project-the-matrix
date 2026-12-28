#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "core/commands/command.hpp"

namespace matrix::settings {

/// One choice of the user. Names that start with "window." belong to the window, which keeps its layout
/// there.
struct SettingInfo {
    std::string name{};  ///< such as saving.mode
    std::string page{};  ///< heading in the settings window
    std::string help{};
    std::string kind{};  ///< text, number, flag, choice, or table
    Json standard;
    std::vector<std::string> choices{};
};
[[nodiscard]] const std::vector<SettingInfo>& list_settings();

/// Places that win over the user's own choice, the last one most. Each holds values by name.
struct Levels {
    Json project = Json::object();
    Json study = Json::object();
    Json command_line = Json::object();
};

struct Setting {
    Json value;
    std::string level{};  ///< default, user, project, study, or command line
};

/// $XDG_CONFIG_HOME/matrix, or ~/.config/matrix
std::filesystem::path config_folder();
/// $XDG_STATE_HOME/matrix, or ~/.local/state/matrix. For logs and recent projects
std::filesystem::path state_folder();

/// The value that wins. E-CONFIG if the user's file is damaged, E-NOTFOUND for an unknown name.
Outcome<Setting> read_setting(const std::string& name, const Levels& levels = {});
/// The same, but a damaged file or an unknown name gives the default.
Json value_of(const std::string& name);

/// Saves the user's choice after a check. Null brings the default back.
Outcome<Setting> write_setting(const std::string& name, const Json& value);
Outcome<Setting> reset_setting(const std::string& name);

/// All final values, saved with each run.
Outcome<Json> combined(const Levels& levels);
/// The user's choices that differ from the defaults.
Outcome<Json> changed_settings();
/// Names whose name, page, or help holds all these words.
std::vector<SettingInfo> search_settings(const std::string& words);

/// One file for another computer. The list of trusted folders stays here, because it means nothing elsewhere.
Outcome<Json> export_settings(const std::filesystem::path& path);
/// Values that this version does not know are left out, and named.
Outcome<std::vector<Problem>> import_settings(const std::filesystem::path& path);

/// Checks one value, and gives it in its proper form.
Outcome<Json> check_value(const std::string& name, const Json& value);

}  // namespace matrix::settings
