#pragma once

#include "core/geometry/export/export.hpp"
#include "core/geometry/import/import.hpp"
#include "core/geometry/mesh/make.hpp"
#include "core/geometry/mesh/store.hpp"
#include "core/geometry/repair/fix.hpp"

/// One step on one file, with no project. The source is never changed.
namespace matrix::geometry {

struct FileCheck {
    std::string format;    ///< such as STL
    std::string unit;      ///< in which the file was written
    bool is_mesh = false;  ///< filled with elements, not only a skin
    std::size_t points = 0;
    std::size_t triangles = 0;  ///< of the skin
    std::size_t elements = 0;
    std::vector<std::string> bodies;   ///< names of the parts in a CAD file
    std::vector<std::string> regions;  ///< names of the groups in a mesh
    SurfaceReport surface;             ///< of the skin
    Quality quality;                   ///< of the elements
    std::vector<Problem> problems;
    std::vector<Problem> warnings;  ///< what the file holds and we leave out
};

/// Reads any shape or mesh and says what is wrong with it.
Outcome<FileCheck> check_file(const std::filesystem::path& source, const std::optional<units::Unit>& unit);
FileCheck check_imported(const Imported& imported);

using MeshedFile = MeshedShape;

/// Meshes the skin of any shape or mesh. The ending of `target` chooses the format.
Outcome<MeshedFile> mesh_file(const std::filesystem::path& source, const std::filesystem::path& target,
                              const std::optional<units::Unit>& unit, MeshOptions options,
                              const Mesher& mesher);

/// Repairs the skin and saves it as a shape.
Outcome<RepairReport> repair_file(const std::filesystem::path& source, const std::filesystem::path& target,
                                  const std::optional<units::Unit>& unit, const RepairOptions& options);

/// From one format to another. The report names what the new one cannot hold.
Outcome<ExportReport> convert_file(const std::filesystem::path& source, const std::filesystem::path& target,
                                   const ImportOptions& read, const ExportOptions& write);

}  // namespace matrix::geometry
