#pragma once

#include <filesystem>
#include <string>

#include "core/commands/command.hpp"

namespace matrix::adapters {

inline constexpr const char* kToolSettings = "tools.yaml";

/// Changed settings of the tools in a project, by tool and then by FEATURE.SETTING. Empty if there are none.
Outcome<Json> read_tool_settings(const std::filesystem::path& project_folder);
/// The same, from the text of that file.
Outcome<Json> tool_settings_in(const std::string& text);

}  // namespace matrix::adapters
