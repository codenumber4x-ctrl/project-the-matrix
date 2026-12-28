#pragma once

#include <vector>

#include "core/geometry/shapes.hpp"

namespace matrix::geometry {

struct Hole {
    std::vector<std::int32_t> corners;  ///< around the hole, in the direction its patch needs
    double width_m = 0.0;               ///< diagonal of the box around it
    std::size_t neighbour = 0;          ///< number of a triangle at its rim
};

/// Closed rims of a skin whose triangles agree with their neighbours.
std::vector<Hole> find_holes(const Surface& surface);

/// The triangles with the smallest area that close the hole, without new points. Empty if it has too many
/// corners, or if a triangle would lie on an edge that is already full.
std::vector<Triangle> fill_hole(const Surface& surface, const Hole& hole);

}  // namespace matrix::geometry
