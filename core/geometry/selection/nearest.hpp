#pragma once

#include <array>
#include <vector>

#include "core/geometry/shapes.hpp"

namespace matrix::geometry {

inline Point middle_of(const std::vector<Point>& places) {
    Point sum{};
    for (const auto& p : places) sum = sum + p;
    return (1.0 / static_cast<double>(places.size())) * sum;
}

/// Of length 1, or zero for a triangle without area.
Point normal_of(const std::array<Point, 3>& triangle);

/// The point of the triangle that is nearest to `p`.
Point nearest_on(const std::array<Point, 3>& triangle, const Point& p);

}  // namespace matrix::geometry
