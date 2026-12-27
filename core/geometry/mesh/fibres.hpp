#pragma once

#include <vector>

#include "core/errors/outcome.hpp"
#include "core/geometry/shapes.hpp"

namespace matrix::geometry {

/// One fibre direction per element, as unit vectors. The fibres follow the steepest way of a
/// smooth value that is 0 at the `start` points, 1 at the `end` points, and does not leave
/// through the sides (Laplace's equation, linear elements).
Outcome<std::vector<Point>> make_fibres(const Mesh& mesh, const std::vector<std::int32_t>& start,
                                        const std::vector<std::int32_t>& end);

}  // namespace matrix::geometry
