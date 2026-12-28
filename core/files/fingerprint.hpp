#pragma once

#include <filesystem>
#include <string>
#include <string_view>

#include "core/errors/outcome.hpp"

namespace matrix::files {

/// SHA-256 of a text, as 64 letters and digits.
std::string fingerprint_of(std::string_view data);

/// SHA-256 of a file, to know if it changed.
Outcome<std::string> fingerprint(const std::filesystem::path& path);

}  // namespace matrix::files
