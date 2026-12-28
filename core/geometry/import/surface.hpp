#pragma once

#include <filesystem>
#include <optional>

#include "core/files/atomic_write.hpp"
#include "core/geometry/shapes.hpp"
#include "core/units/quantity.hpp"

namespace matrix::geometry {

/// The skin of any shape or mesh that import_file can read, in metres. STL and the like hold no unit, so
/// without one this answers E-UNIT and the user is asked. Corners at exactly the same place become one point.
Outcome<Surface> read_surface(const std::filesystem::path& path, const std::optional<units::Unit>& unit);

/// Writes a binary STL, in metres.
Outcome<files::Written> write_surface(const std::filesystem::path& path, const Surface& surface);

}  // namespace matrix::geometry
