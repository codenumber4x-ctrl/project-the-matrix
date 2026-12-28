#pragma once

#include <filesystem>

#include "core/errors/outcome.hpp"
#include "core/settings/settings.hpp"

namespace matrix {

/// False for a project from someone else. Then nothing in it may run: no script, no equation, no plugin.
bool is_trusted(const std::filesystem::path& project);

/// Remembers the user's choice for this folder and all below it.
Outcome<settings::Setting> trust_project(const std::filesystem::path& project, bool trusted);

}  // namespace matrix
