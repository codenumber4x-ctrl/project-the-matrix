#pragma once

#include <vector>

#include "core/geometry/shapes.hpp"

namespace matrix::geometry {

/// The direction in which a shape is longest, as a unit vector. Its largest part is positive,
/// so "low" and "high" ends mean the same thing every time.
Point long_axis(const std::vector<Point>& points);

/// Numbers of the points that lie between two shares of the length along a direction:
/// 0 is the low end, 1 is the high end.
std::vector<std::int32_t> select_along(const std::vector<Point>& points, const Point& direction, double from,
                                       double to);

}  // namespace matrix::geometry
