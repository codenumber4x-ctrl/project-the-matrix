#include "core/geometry/import/import.hpp"

#include <format>

#include "core/geometry/formats/table.hpp"
#include "core/geometry/formats/text.hpp"
#include "core/geometry/import/cad.hpp"
#include "core/geometry/import/unit.hpp"
#include "core/geometry/mesh/quality.hpp"
#include "core/geometry/repair/fix.hpp"

namespace matrix::geometry {
namespace {

void scale(std::vector<Point>& points, double factor) {
    if (factor == 1.0) return;
    for (auto& p : points) p = factor * p;
}

}  // namespace

Outcome<Imported> import_file(const std::filesystem::path& path, const ImportOptions& options) {
    if (is_cad(path)) return read_cad(path, options);
    const auto file = path.filename().string();
    const auto* format = formats::find_format(path);
    if (format == nullptr) {
        return Problem{
            "E-READ", std::format("{} cannot be read: its ending is not known", file),
            "Use STEP, IGES, BREP, or one of " + formats::endings_that([](const auto&) { return true; })};
    }
    const auto data = files::read_all(path);
    if (!data) return data.problem();
    const auto unit = unit_of(data.value(), file, options.unit);
    if (!unit) return unit.problem();

    Imported result{.format = format->name, .unit = unit.value().text, .parts = {}, .warnings = {}};
    auto& part = result.parts.emplace_back();
    if (format->read_shape) {
        auto surface = format->read_shape(data.value(), file);
        if (!surface) return surface.problem();
        part.surface = std::move(surface.value());
    } else {
        const auto raw = format->read_mesh(data.value(), file);
        if (!raw) return raw.problem();
        for (const auto& [what, count] : raw.value().left_out) {
            result.warnings.push_back(
                {"E-READ", std::format("{} also holds {} {}, which are left out", file, count, what),
                 "Nothing to do, unless you need them"});
        }
        if (raw.value().tets.empty() && !raw.value().triangles.empty()) {
            auto surface = formats::to_surface(raw.value(), file);
            if (!surface) return surface.problem();
            part.surface = std::move(surface.value());
        } else {
            auto mesh = formats::to_mesh(raw.value(), file);
            if (!mesh) return mesh.problem();
            part.surface = surface_of(mesh.value());
            drop_unused_points(part.surface);
            part.mesh = std::move(mesh.value());
            scale(part.mesh->points, unit.value().factor);
        }
    }
    if (part.surface.triangles.empty()) return formats::damaged(file, "it holds no triangles");
    scale(part.surface.points, unit.value().factor);
    return result;
}

Surface joined(const Imported& imported) {
    Surface all;
    for (const auto& part : imported.parts) {
        const auto first = static_cast<std::int32_t>(all.points.size());
        all.points.insert(all.points.end(), part.surface.points.begin(), part.surface.points.end());
        for (const auto& t : part.surface.triangles) {
            all.triangles.push_back({t[0] + first, t[1] + first, t[2] + first});
        }
    }
    return all;
}

}  // namespace matrix::geometry
