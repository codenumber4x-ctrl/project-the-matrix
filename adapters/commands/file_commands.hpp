#pragma once

#include "core/commands/command.hpp"

namespace matrix {

/// Commands for single files, parts, and meshes.
void add_file_commands();

namespace commands {

/// Puts Open CASCADE, the meshers, and the checks of the solvers in their tables. Safe to call again.
void add_file_tools();

// One step on one file, with the inputs that the commands have. They need no session.
Outcome<Result> check_file(const Json& inputs);
Outcome<Result> mesh_file(const Json& inputs, Progress& progress);
Outcome<Result> repair_file(const Json& inputs);
Outcome<Result> convert_file(const Json& inputs);

}  // namespace commands
}  // namespace matrix
