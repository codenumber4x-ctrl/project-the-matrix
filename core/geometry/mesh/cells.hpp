#pragma once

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
    /// The cells on both sides of each face. The corners run counter-clockwise seen from the second one,
    /// which is -1 at the skin.
    std::vector<std::array<std::int32_t, 2>> cells;
    std::size_t count = 0;  ///< of the cells
};

/// Writes a .vtu file, which ParaView opens.
Outcome<files::Written> write_vtu(const std::filesystem::path& path, const CellMesh& mesh,
                                  const std::vector<Field>& fields);

}  // namespace matrix::geometry
