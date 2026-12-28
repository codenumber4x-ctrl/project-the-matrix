#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "core/geometry/import/import.hpp"

namespace matrix::geometry {

struct ExportOptions {
    std::optional<units::Unit> unit{};  ///< in which the numbers are written. Nothing: metres
    std::string version{};              ///< for .msh: 2.2, also when it is empty, or 4.1
};

struct ExportReport {
    std::filesystem::path file;
    std::string format;
    std::string unit;
    std::size_t points = 0, triangles = 0, elements = 0;
    std::vector<Problem> lost;  ///< what this format cannot hold
};

/// Refuses an ending that nothing can write, before any long work. `mesh` says that there are elements.
Outcome<files::Written> check_target(const std::filesystem::path& target, bool mesh);

/// STL, OBJ, PLY, VTP, and STEP, IGES, or BREP with a flat face for each triangle.
Outcome<ExportReport> export_shape(const Surface& surface, const std::filesystem::path& target,
                                   const ExportOptions& options);

/// Gmsh, VTK, Abaqus, Nastran, and FEBio. Regions are kept as named groups. A format for shapes gets the
/// skin.
Outcome<ExportReport> export_mesh(const Mesh& mesh, const std::filesystem::path& target,
                                  const ExportOptions& options);

/// All bodies of a file, as elements where the format can hold them.
Outcome<ExportReport> export_file(const Imported& imported, const std::filesystem::path& target,
                                  const ExportOptions& options);

}  // namespace matrix::geometry
