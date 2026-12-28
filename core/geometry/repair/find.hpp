#pragma once

#include "core/errors/outcome.hpp"
#include "core/geometry/shapes.hpp"

namespace matrix::geometry {

/// What is wrong with a surface. Crossing triangles are not looked for yet.
struct SurfaceReport {
    std::size_t open_edges = 0;      ///< edges with one triangle: holes
    std::size_t crowded_edges = 0;   ///< edges with more than two triangles
    std::size_t flipped_edges = 0;   ///< neighbours that face opposite ways
    std::size_t flat_triangles = 0;  ///< also those with two equal corners, whose edges are not counted
    std::size_t pieces = 0;          ///< separate parts of the surface
    double volume_m3 = 0.0;          ///< negative if the surface is inside out. Only exact when closed
    double volume_doubt = 0.0;       ///< how much the holes leave open, as a part of the volume
    double area_m2 = 0.0;
    Point low{};
    Point high{};

    [[nodiscard]] bool closed() const { return open_edges == 0 && crowded_edges == 0 && flipped_edges == 0; }
};

SurfaceReport find_problems(const Surface& surface);

/// The same in words, with what to do.
std::vector<Problem> problems_of(const SurfaceReport& report);

/// For each separate part of the surface, the diagonal of the box around it.
std::vector<double> piece_sizes_m(const Surface& surface);

}  // namespace matrix::geometry
