#pragma once

#include "core/geometry/shapes.hpp"
#include "core/validation/study.hpp"

namespace matrix::engine {

/// The original shape of the part, in metres.
Outcome<geometry::Surface> read_shape(const validation::Study& study);

/// Faults of a shape that the mesher works around, so nobody would see them.
std::vector<validation::Mistake> shape_warnings(const std::vector<Problem>& problems);

}  // namespace matrix::engine
