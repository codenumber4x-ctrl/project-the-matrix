#pragma once

#include "core/geometry/import/import.hpp"

/// STEP, IGES, and BREP through Open CASCADE. This runs in a program of its own, matrix-geometry, because a
/// damaged file can end the library in a way that cannot be caught. See client.hpp.
namespace matrix::opencascade {

/// Each solid becomes one part of triangles, with its name and place in the assembly. A body without a solid
/// gives its faces. STEP and IGES state their unit, BREP does not.
Outcome<geometry::Imported> read(const std::filesystem::path& path, const geometry::ImportOptions& options);

/// STEP, IGES, or BREP in mm, with one flat face for each triangle.
Outcome<files::Written> write(const std::filesystem::path& path, const geometry::Surface& surface,
                              const std::string& name);

}  // namespace matrix::opencascade
