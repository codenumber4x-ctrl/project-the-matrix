#pragma once

#include "adapters/commands/part_files.hpp"

namespace matrix::commands {

/// Adds shapes and meshes to the project as one action. A path may be a folder. If that holds a parts.json,
/// as fetch_z_anatomy.sh writes it, names, kinds, sides, unit, and licence come from there.
Outcome<Result> import_parts(Session& session, const Json& inputs, Progress& progress);

/// Reads the original of a part again, and keeps its name, kind, and tags.
Outcome<Result> refresh_part(Session& session, const Json& inputs, Progress& progress);

}  // namespace matrix::commands
