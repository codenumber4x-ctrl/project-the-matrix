#include "core/geometry/single_file.hpp"

#include <format>

#include "core/geometry/import/surface.hpp"

namespace matrix::geometry {
namespace {

namespace fs = std::filesystem;

/// Everything that can be known now is checked now, not after minutes of work.
std::optional<Problem> check_paths(const fs::path& source, const fs::path& target, bool mesh) {
    if (const auto checked = check_target(target, mesh); !checked) return checked.problem();
    std::error_code ignored;
    if (fs::equivalent(source, target, ignored)) {
        return Problem{"E-INPUT", "The new file would replace the original", "Give another name"};
    }
    return std::nullopt;
}

}  // namespace

FileCheck check_imported(const Imported& imported) {
    FileCheck check;
    check.format = imported.format;
    check.unit = imported.unit;
    check.warnings = imported.warnings;
    const Surface skin = joined(imported);
    for (const auto& part : imported.parts) {
        if (!part.name.empty()) check.bodies.push_back(part.name);
    }
    if (const auto& mesh = imported.parts.front().mesh) {
        check.is_mesh = true;
        check.elements = mesh->tets.size();
        check.quality = check_quality(*mesh);
        for (const auto& region : mesh->regions) check.regions.push_back(region.name);
        check.points = mesh->points.size();
    } else {
        check.points = skin.points.size();
    }
    check.triangles = skin.triangles.size();
    check.surface = find_problems(skin);
    check.problems = problems_of(check.surface);
    if (const auto& bad = check.quality.inverted; !bad.empty()) {
        check.problems.push_back(
            {"E-MESH",
             std::format("{} elements are inside out, the first is number {}", bad.size(), bad[0] + 1),
             "Mesh again, or use another mesher"});
    }
    return check;
}

Outcome<FileCheck> check_file(const fs::path& source, const std::optional<units::Unit>& unit) {
    const auto imported = import_file(source, {.unit = unit});
    if (!imported) return imported.problem();
    return check_imported(imported.value());
}

Outcome<MeshedFile> mesh_file(const fs::path& source, const fs::path& target,
                              const std::optional<units::Unit>& unit, MeshOptions options,
                              const Mesher& mesher) {
    if (const auto problem = check_paths(source, target, true)) return *problem;
    if (check_target(target, false)) {
        return Problem{"E-EXPORT", std::format("{} can hold only a skin", target.filename().string()),
                       "Use .msh for Gmsh, or .vtu for ParaView"};
    }
    const auto surface = read_surface(source, unit);
    if (!surface) return surface.problem();
    auto made = make_mesh(surface.value(), options, mesher);
    if (!made) return made;
    if (const auto written = export_mesh(made.value().mesh, target, {}); !written) return written.problem();
    return made;
}

Outcome<RepairReport> repair_file(const fs::path& source, const fs::path& target,
                                  const std::optional<units::Unit>& unit, const RepairOptions& options) {
    if (const auto problem = check_paths(source, target, false)) return *problem;
    const auto surface = read_surface(source, unit);
    if (!surface) return surface.problem();
    auto repaired = repair_shape(surface.value(), options);
    if (!repaired) return repaired.problem();
    if (const auto written = export_shape(repaired.value().surface, target, {}); !written)
        return written.problem();
    return std::move(repaired.value().report);
}

Outcome<ExportReport> convert_file(const fs::path& source, const fs::path& target, const ImportOptions& read,
                                   const ExportOptions& write) {
    if (const auto problem = check_paths(source, target, true)) return *problem;
    const auto imported = import_file(source, read);
    if (!imported) return imported.problem();
    auto report = export_file(imported.value(), target, write);
    if (report) {
        auto& lost = report.value().lost;
        lost.insert(lost.end(), imported.value().warnings.begin(), imported.value().warnings.end());
    }
    return report;
}

}  // namespace matrix::geometry
