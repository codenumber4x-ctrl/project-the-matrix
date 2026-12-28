#pragma once

#include "core/geometry/shapes.hpp"

namespace matrix::geometry {

/// The same solid with ten-point elements: one more point in the middle of each edge, shared by all
/// neighbours. The old points keep their numbers.
Mesh add_middle_points(const Mesh& mesh);

/// The same solid with elements of half the size: each is cut into eight, which follow each other. The old
/// points keep their numbers. Middle points are left out.
Mesh halve_elements(const Mesh& mesh);

}  // namespace matrix::geometry
