#include "core/geometry/export/export.hpp"

#include <algorithm>
#include <format>
#include <map>

#include "core/geometry/formats/table.hpp"
#include "core/geometry/formats/text.hpp"
#include "core/geometry/import/cad.hpp"
#include "core/geometry/import/unit.hpp"
#include "core/geometry/mesh/quality.hpp"
#include "core/geometry/repair/fix.hpp"

namespace matrix::geometry {
namespace {

const units::Unit kMetre{.factor = 1.0, .offset = 0.0, .dimension = units::kLength, .text = "m"};
constexpr std::string_view kUseAnother = "Choose another format, such as .vtu, if you need it";

Outcome<units::Unit> unit_for(const ExportOptions& options) {
    return options.unit ? check_length(*options.unit) : Outcome<units::Unit>(kMetre);
}

template <class Shape>
Shape in_unit(Shape shape, const units::Unit& unit) {
    if (unit.factor != 1.0) {
        for (auto& p : shape.points) {
            for (double& x : p) x /= unit.factor;
        }
    }
    return shape;
}

/// What a mesh format cannot hold of the regions.
std::vector<Problem> lost_regions(const Mesh& mesh, const std::string& ending, const std::string& version) {
    std::vector<Problem> lost;
    if (ending == ".bdf" || ending == ".nas" || (ending == ".msh" && version != "4.1")) {
        std::vector<int> times(mesh.tets.size());
        for (const auto& region : mesh.regions) {
            for (const auto tet : region.tets) ++times[static_cast<std::size_t>(tet)];
        }
        if (const auto count = std::ranges::count_if(times, [](int n) { return n > 1; }); count > 0) {
            lost.push_back(
                {"E-EXPORT",
                 std::format("{} elements belong to more than one region. Only the first is kept", count),
                 ending == ".msh" ? "Use version 4.1, which holds all of them" : std::string(kUseAnother)});
        }
    }
    if (ending == ".inp") {
        std::map<Triangle, int> sides;
        const auto sorted = [](Triangle t) { return std::ranges::sort(t), t; };
        std::size_t loose = 0;
        for (const auto& region : mesh.regions) {
            if (!region.faces.empty() && sides.empty()) {
                for (const auto& t : mesh.tets) {
                    for (const auto& c : formats::kSides) ++sides[sorted({t[c[0]], t[c[1]], t[c[2]]})];
                }
            }
            for (const auto& face : region.faces) loose += !sides.contains(sorted(face));
        }
        if (loose > 0) {
            lost.push_back({"E-EXPORT", std::format("{} faces of regions are not sides of elements", loose),
                            std::string(kUseAnother)});
        }
    }
    const auto empty = std::ranges::count_if(
        mesh.regions, [](const Region& r) { return r.tets.empty() && r.faces.empty() && r.points.empty(); });
    if (empty > 0) lost.push_back({"E-EXPORT", std::format("{} regions are empty", empty), "Nothing to do"});
    return lost;
}

}  // namespace

Outcome<files::Written> check_target(const std::filesystem::path& target, bool mesh) {
    const auto ending = formats::ending_of(target);
    const auto* format = formats::find_format(target);
    const bool shape = format != nullptr ? bool{format->write_shape} : is_cad(target);
    if (!shape && !(format != nullptr && format->write_mesh)) {
        return Problem{"E-EXPORT", std::format("Nothing can be written as \"{}\" yet", ending),
                       std::format("For meshes use {}. For shapes use {}, .step, .iges, or .brep",
                                   formats::endings_that([](const auto& f) { return bool{f.write_mesh}; }),
                                   formats::endings_that([](const auto& f) { return bool{f.write_shape}; }))};
    }
    if (!mesh && !shape) {
        return Problem{"E-EXPORT", std::format("{} holds solid elements, and this is only a skin", ending),
                       "Mesh it first, or use .stl, .obj, .ply, or .vtp"};
    }
    std::error_code ignored;
    if (const auto folder = std::filesystem::absolute(target).parent_path();
        !std::filesystem::is_directory(folder, ignored)) {
        return Problem{"E-INPUT", std::format("The folder {} does not exist", folder.string()),
                       "Create it, or choose another"};
    }
    return files::Written{};
}

Outcome<ExportReport> export_shape(const Surface& given, const std::filesystem::path& target,
                                   const ExportOptions& options) {
    if (const auto checked = check_target(target, false); !checked) return checked.problem();
    const auto unit = unit_for(options);
    if (!unit) return unit.problem();
    auto surface = given;
    drop_unused_points(surface);
    ExportReport report{.file = target, .format = "", .unit = unit.value().text, .lost = {}};
    report.points = surface.points.size();
    report.triangles = surface.triangles.size();
    if (is_cad(target)) {
        report.format = "CAD";
        report.unit = "mm";
        report.lost.push_back({"E-EXPORT",
                               "Each triangle became a flat face. A scan cannot become an exact shape",
                               "Draw the shape in a CAD program if you need smooth faces"});
        const auto written = write_cad(target, surface, target.stem().string());
        if (!written) return written.problem();
        return report;
    }
    const auto* format = formats::find_format(target);
    report.format = format->name;
    if (!format->keeps_unit) {
        report.lost.push_back(
            {"E-EXPORT", std::format("{} holds no unit. Its numbers are in {}", format->name, report.unit),
             "Say so when you open it elsewhere"});
    }
    const auto text = format->write_shape(in_unit(std::move(surface), unit.value()), unit_note(unit.value()));
    if (const auto written = files::write_safely(target, text); !written) return written.problem();
    return report;
}

Outcome<ExportReport> export_mesh(const Mesh& mesh, const std::filesystem::path& target,
                                  const ExportOptions& options) {
    if (const auto checked = check_target(target, true); !checked) return checked.problem();
    const auto* format = formats::find_format(target);
    if (format == nullptr || !format->write_mesh) {
        auto report = export_shape(surface_of(mesh), target, options);
        if (report) {
            report.value().lost.push_back(
                {"E-EXPORT",
                 std::format("Only the skin was written, without {} elements and {} regions",
                             mesh.tets.size(), mesh.regions.size()),
                 std::string(kUseAnother)});
        }
        return report;
    }
    const auto unit = unit_for(options);
    if (!unit) return unit.problem();
    const bool gmsh = format->ending == ".msh";
    if (!options.version.empty() && !(gmsh && (options.version == "2.2" || options.version == "4.1"))) {
        return Problem{"E-INPUT",
                       std::format("{} cannot be written as version {}", format->name, options.version),
                       "Leave it out, or use 2.2 or 4.1 for Gmsh"};
    }
    ExportReport report{.file = target,
                        .format = format->name,
                        .unit = unit.value().text,
                        .points = mesh.points.size(),
                        .elements = mesh.tets.size(),
                        .lost = lost_regions(mesh, format->ending, options.version)};
    const auto scaled = in_unit(mesh, unit.value());
    const auto note = unit_note(unit.value());
    const auto text = gmsh && options.version == "4.1" ? formats::write_gmsh_4(scaled, note)
                                                       : format->write_mesh(scaled, note);
    if (const auto written = files::write_safely(target, text); !written) return written.problem();
    return report;
}

Outcome<ExportReport> export_file(const Imported& imported, const std::filesystem::path& target,
                                  const ExportOptions& options) {
    if (imported.parts.size() == 1) {
        const auto& part = imported.parts.front();
        return part.mesh ? export_mesh(*part.mesh, target, options)
                         : export_shape(part.surface, target, options);
    }
    auto report = export_shape(joined(imported), target, options);
    if (report) {
        report.value().lost.push_back(
            {"E-EXPORT", std::format("{} parts became one, without their names", imported.parts.size()),
             "Import the file into a project, and export each part"});
    }
    return report;
}

}  // namespace matrix::geometry
