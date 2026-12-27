#pragma once

#include <vector>

#include "core/geometry/shapes.hpp"

namespace matrix::geometry {

struct Quality {
    std::vector<std::size_t> inverted;  ///< numbers of flat or inside-out elements, from 0
    double worst_shape = 1.0;           ///< 1 is a regular element, 0 is flat
    std::size_t worst = 0;              ///< number of that element
    double volume_m3 = 0.0;
};

double volume_of(const Mesh& mesh, std::size_t tet);
Quality check_quality(const Mesh& mesh);

/// The outer skin of a mesh, facing outwards.
Surface surface_of(const Mesh& mesh);

}  // namespace matrix::geometry
