#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <vector>

#include "core/files/atomic_write.hpp"
#include "core/geometry/shapes.hpp"

namespace matrix::geometry {

struct Field;

/// Cells with any number of flat faces, for solvers that do not use four-sided elements.
struct CellMesh {
    std::vector<Point> points;
    std::vector<std::int32_t> corners;  ///< of all faces, one after the other
    std::vector<std::int64_t> ends;     ///< of each face, in `corners`
    /// The cells on both sides of each face. The second one is -1 at the skin. The corners run
    /// counter-clockwise for a viewer on the side of the second one.
    std::vector<std::array<std::int32_t, 2>> cells;
    std::size_t count = 0;  ///< of the cells

    [[nodiscard]] std::vector<std::int32_t> face(std::size_t number) const;
};

/// Sizes in metres.
struct CellSizes {
    std::vector<Point> face_middle;
    std::vector<Point> face_area;  ///< as an arrow across the face, towards the second cell
    std::vector<Point> cell_middle;
    std::vector<double> cell_volume;
};
CellSizes measure(const CellMesh& mesh);

/// Writes a .vtu file, which ParaView opens.
Outcome<files::Written> write_vtu(const std::filesystem::path& path, const CellMesh& mesh,
                                  const std::vector<Field>& fields);

}  // namespace matrix::geometry
