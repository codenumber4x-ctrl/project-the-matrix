#pragma once

#include <memory>
#include <string>
#include <vector>

#include "adapters/contract/adapter.hpp"

namespace matrix::adapters {

using Tool = std::shared_ptr<const Adapter>;

/// The bundled tools, and then those that the user added with link_tool. A faulty description of a user's
/// tool goes to `problems`, so that one bad file never hides the others.
std::vector<Tool> list_tools(std::vector<Problem>* problems = nullptr);
Outcome<Tool> find_tool(const std::string& name);

/// Is it here, does it start, and which version is it?
struct ToolState {
    std::string state;  ///< installed, missing, broken, or own: a copy of the user
    std::string version;
    std::string path;
    std::string fix;  ///< what to do if it is missing or broken
};
ToolState state_of(const Adapter& tool);

/// `path` is a program, to use in place of the bundled one, or a folder with a plugin.yaml that describes a
/// new tool. It must start. An empty path takes the link away.
Outcome<Result> link_tool(const std::string& name, const std::filesystem::path& path);
/// Empty if the user has no copy of his own.
std::filesystem::path linked_program(const std::string& name);

/// $XDG_CONFIG_HOME/matrix, or .config/matrix in the home folder. Settings of the user, for all projects.
std::filesystem::path user_folder();
/// $XDG_CACHE_HOME/matrix, or .cache/matrix in the home folder. Everything in it can be made again.
std::filesystem::path cache_folder();
/// $MATRIX_TOOLS, or .tools of the project this was built from. The same rule as engine::find_tool.
std::filesystem::path tools_folder();

/// Changed settings of the tools in a project, by tool and then by FEATURE.SETTING. Empty if there are none.
Outcome<Json> read_tool_settings(const std::filesystem::path& project_folder);
/// The same, from the text of that file.
Outcome<Json> tool_settings_in(const std::string& text);
inline constexpr const char* kToolSettings = "tools.yaml";

}  // namespace matrix::adapters
