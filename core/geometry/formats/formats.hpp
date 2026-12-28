#pragma once

#include <string>
#include <string_view>

#include "core/geometry/formats/raw_mesh.hpp"
#include "core/geometry/mesh/cells.hpp"
#include "core/geometry/mesh/store.hpp"

/// One reader and one writer for each file format. They work on the text of a file, in the file's own unit.
/// `file` is the name to use in messages, and `note` is a line that says the unit, see import/unit.hpp.
namespace matrix::geometry::formats {

// Meshes
Outcome<RawMesh> read_gmsh(std::string_view data, const std::string& file);  ///< text, 2.x and 4.1
std::string write_gmsh_2(const Mesh& mesh, std::string_view note);
std::string write_gmsh_4(const Mesh& mesh, std::string_view note);
Outcome<RawMesh> read_vtk(std::string_view data, const std::string& file);  ///< legacy, text and binary
std::string write_vtk(const Mesh& mesh, std::string_view note);
Outcome<RawMesh> read_abaqus(std::string_view data, const std::string& file);
std::string write_abaqus(const Mesh& mesh, std::string_view note);
Outcome<RawMesh> read_nastran(std::string_view data, const std::string& file);
std::string write_nastran(const Mesh& mesh, std::string_view note);
Outcome<RawMesh> read_febio(std::string_view data, const std::string& file);  ///< 2.5, 3.0, and 4.0
std::string write_febio(const Mesh& mesh, std::string_view note);
Outcome<RawMesh> read_vtk_xml(std::string_view data, const std::string& file);  ///< .vtu and .vtp
/// Faces of regions become triangles beside the elements, unless there are fields, whose values belong to
/// elements alone.
Outcome<std::string> write_vtu(const Mesh& mesh, const std::vector<Field>& fields, std::string_view note);
Outcome<std::string> write_vtu(const CellMesh& mesh, const std::vector<Field>& fields, std::string_view note);

// Shapes
Outcome<Surface> read_stl(std::string_view data, const std::string& file);
std::string write_stl(const Surface& surface);  ///< binary. The format has no place for a unit
Outcome<Surface> read_obj(std::string_view data, const std::string& file);
std::string write_obj(const Surface& surface, std::string_view note);
Outcome<Surface> read_ply(std::string_view data, const std::string& file);
std::string write_ply(const Surface& surface, std::string_view note);  ///< binary, all digits kept
std::string write_vtp(const Surface& surface, std::string_view note);

/// In VTK files a region is a row of 0 and 1 with this before its name.
inline constexpr std::string_view kRegion = "region:";

/// Elements that belong to exactly the same regions.
struct Family {
    std::vector<std::size_t> regions;
    std::vector<std::size_t> members;
};
/// For formats that give each element one number. `choose` picks the list of a region that is meant.
std::vector<Family> families(const Mesh& mesh, std::size_t count,
                             const std::vector<std::int32_t> Region::* choose);

}  // namespace matrix::geometry::formats
