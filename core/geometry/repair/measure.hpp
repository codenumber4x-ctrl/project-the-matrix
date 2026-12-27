#pragma once

#include "core/geometry/shapes.hpp"

namespace matrix::geometry {

struct Change {
    double largest_move_m = 0.0;  ///< between corners of one surface and the other, both ways
    double volume_change = 0.0;   ///< as a part of the first volume
};

Change measure_change(const Surface& before, const Surface& after);

/// Distance from a point to the nearest place on one triangle.
double distance(const Point& p, const Point& a, const Point& b, const Point& c);

}  // namespace matrix::geometry
