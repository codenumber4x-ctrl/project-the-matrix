#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>

#include "core/errors/outcome.hpp"

namespace matrix::files {

/// SHA-256 as 64 letters. Two files with the same one are the same file.
Outcome<std::string> fingerprint(const std::filesystem::path& path);
std::string fingerprint_of(std::string_view data);

}  // namespace matrix::files
