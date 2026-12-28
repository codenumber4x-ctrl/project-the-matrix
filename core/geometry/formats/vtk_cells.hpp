#pragma once

#include <optional>
#include <string>
#include <vector>

#include "core/geometry/formats/raw_mesh.hpp"

namespace matrix::geometry::formats {

/// What both kinds of VTK files hold, after their own way of writing numbers was undone.
struct VtkArray {
    std::string name;
    bool whole = false;  ///< of a type for whole numbers
    std::size_t width = 1;
    std::vector<double> values;
};
struct VtkPiece {
    std::vector<double> points;   ///< x, y, z after each other
    std::vector<double> corners;  ///< of all cells after each other
    std::vector<double> ends;     ///< for each cell, the number of corners up to its end
    std::vector<double> kinds;    ///< VTK's numbers of kinds
    std::vector<VtkArray> on_points, on_cells;
};

inline constexpr int kVtkVertex = 1, kVtkTriangle = 5, kVtkPolygon = 7, kVtkTet = 10, kVtkHex = 12,
                     kVtkCurvedTet = 24, kVtkAnyCell = 42;

/// Adds the points, cells, and regions of one piece. Polygons are cut into triangles.
std::optional<Problem> add_piece(RawMesh& raw, const VtkPiece& piece, const std::string& file);

}  // namespace matrix::geometry::formats
