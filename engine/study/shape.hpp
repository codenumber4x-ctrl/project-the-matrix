#pragma once

#include "core/geometry/shapes.hpp"
#include "core/validation/study.hpp"

namespace matrix::engine {

/// The original shape of the part, in metres.
Outcome<geometry::Surface> read_shape(const validation::Study& study);

/// Faults of a shape that the mesher works around, so nobody would see them.
std::vector<validation::Mistake> shape_warnings(const std::vector<Problem>& problems);

/// The files with the shapes of all parts.
std::vector<std::filesystem::path> shapes_of(const validation::Study& study);

/// The finished meshes that a study names.
std::vector<std::filesystem::path> meshes_of(const validation::Study& study);

}  // namespace matrix::engine
