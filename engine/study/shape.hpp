#pragma once

#include "core/geometry/shapes.hpp"
#include "core/validation/study.hpp"

namespace matrix::engine {

/// The original shape of the part, in metres.
Outcome<geometry::Surface> read_shape(const validation::Study& study);

/// Faults of a shape that the mesher works around, so nobody would see them.
std::vector<validation::Mistake> shape_warnings(const std::vector<Problem>& problems);

/// The files with the shapes of all parts, and with their meshes if the study names some.
std::vector<std::filesystem::path> shapes_of(const validation::Study& study);

}  // namespace matrix::engine
