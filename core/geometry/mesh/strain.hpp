#pragma once

#include <array>
#include <vector>

#include "core/geometry/shapes.hpp"

namespace matrix::geometry {

/// The smallest and the largest strain of each element after its points moved, in the directions where it is
/// only stretched. Strain is the change of a length, divided by the length at rest.
std::vector<std::array<double, 2>> principal_strains(const Mesh& mesh, const std::vector<Point>& move_m);

}  // namespace matrix::geometry
