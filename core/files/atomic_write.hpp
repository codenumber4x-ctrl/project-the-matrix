#pragma once

#include <filesystem>
#include <string_view>

#include "core/errors/outcome.hpp"

namespace matrix::files {

struct Written {};

/// Writes beside the file, then replaces it in one step. A crash leaves the old or the new file.
Outcome<Written> write_safely(const std::filesystem::path& path, std::string_view data);

Outcome<std::string> read_all(const std::filesystem::path& path);

}  // namespace matrix::files
