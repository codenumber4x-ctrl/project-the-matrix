#include "core/geometry/formats/table.hpp"

#include "core/geometry/formats/text.hpp"

namespace matrix::geometry::formats {

const std::vector<Format>& all_formats() {
    static const std::vector<Format> list = [] {
        const auto stl = [](const Surface& surface, std::string_view) { return write_stl(surface); };
        const auto vtu = [](const Mesh& mesh, std::string_view note) {
            return write_vtu(mesh, {}, note).value();  // it can only refuse wrong fields
        };
        return std::vector<Format>{
            {".stl", "STL", read_stl, {}, stl, {}, false},
            {".obj", "OBJ", read_obj, {}, write_obj, {}},
            {".ply", "PLY", read_ply, {}, write_ply, {}},
            {".vtp", "VTK poly data", {}, read_vtk_xml, write_vtp, {}},
            {".msh", "Gmsh", {}, read_gmsh, {}, write_gmsh_2},
            {".vtu", "VTK unstructured grid", {}, read_vtk_xml, {}, vtu},
            {".vtk", "VTK legacy", {}, read_vtk, {}, write_vtk},
            {".inp", "Abaqus", {}, read_abaqus, {}, write_abaqus},
            {".bdf", "Nastran", {}, read_nastran, {}, write_nastran},
            {".nas", "Nastran", {}, read_nastran, {}, write_nastran},
            {".feb", "FEBio", {}, read_febio, {}, write_febio},
        };
    }();
    return list;
}

const Format* find_format(const std::filesystem::path& path) {
    const auto& list = all_formats();
    const auto found = std::ranges::find(list, ending_of(path), &Format::ending);
    return found == list.end() ? nullptr : &*found;
}

std::string endings_that(const std::function<bool(const Format&)>& can) {
    std::string text;
    for (const auto& format : all_formats()) {
        if (can(format)) text += (text.empty() ? "" : ", ") + format.ending;
    }
    return text;
}

}  // namespace matrix::geometry::formats
