#pragma once

#include <functional>

#include "core/geometry/mesh/quality.hpp"
#include "core/geometry/mesh/store.hpp"
#include "core/geometry/repair/find.hpp"
#include "core/geometry/repair/measure.hpp"

/// One step on one file, with no project.
namespace matrix::geometry {

struct FileCheck {
    bool is_mesh = false;  ///< filled with elements, not only a skin
    std::size_t points = 0;
    std::size_t triangles = 0;  ///< of the skin
    std::size_t elements = 0;
    SurfaceReport surface;  ///< of the skin
    Quality quality;        ///< of the elements
    std::vector<Problem> problems;
};

/// What is wrong with a skin, in words.
std::vector<Problem> problems_of(const SurfaceReport& report);

/// Reads an STL, OBJ, or Gmsh file and says what is wrong with it.
Outcome<FileCheck> check_file(const std::filesystem::path& source, const std::optional<units::Unit>& unit);

struct MeshOptions {
    double size_m = 0.0;        ///< wanted length of element edges. 0: 1/20 of the shape's diagonal
    double max_change_m = 0.0;  ///< how far the skin may move. 0: 1/1000 of the diagonal
};

/// Fills a surface with elements. The mesher is handed in, because the core knows no outside tool.
using Mesher = std::function<Outcome<Mesh>(const Surface&, const MeshOptions&)>;

struct MeshedFile {
    Mesh mesh;
    MeshOptions used;
    Quality quality;
    SurfaceReport before;                  ///< the shape as it was read
    std::vector<Problem> before_problems;  ///< what is wrong with it. It is meshed all the same
    Change change;                         ///< from the shape to the skin of the mesh
    int tries = 0;
};

/// Meshes a surface file. The ending of `target` chooses the format: .msh (Gmsh) or .vtu (ParaView).
/// The source is never changed. A mesh with more pieces than the shape is made again, up to three times,
/// because fTetWild gives another mesh each time. Pieces of the shape that are smaller than one element do
/// not count: scans hold invisible specks, and a speck in the mesh would be a loose body for a solver.
Outcome<MeshedFile> mesh_file(const std::filesystem::path& source, const std::filesystem::path& target,
                              const std::optional<units::Unit>& unit, MeshOptions options,
                              const Mesher& mesher);

}  // namespace matrix::geometry
