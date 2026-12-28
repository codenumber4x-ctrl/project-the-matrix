#include "adapters/commands/fibre_file.hpp"

#include <algorithm>
#include <format>
#include <set>

#include "core/geometry/formats/formats.hpp"
#include "core/geometry/formats/text.hpp"
#include "core/geometry/import/unit.hpp"
#include "core/geometry/mesh/fibres.hpp"
#include "core/geometry/mesh/select.hpp"

namespace matrix::commands {
namespace {

using geometry::Mesh;
using Points = std::vector<std::int32_t>;

/// Every point of a region, also those of its faces and elements.
Points points_of(const Mesh& mesh, const geometry::Region& region) {
    std::set<std::int32_t> points(region.points.begin(), region.points.end());
    for (const auto& face : region.faces) points.insert(face.begin(), face.end());
    for (const auto tet : region.tets) {
        const auto& corners = mesh.tets[static_cast<std::size_t>(tet)];
        points.insert(corners.begin(), corners.end());
    }
    return {points.begin(), points.end()};
}

Outcome<Points> find_end(const Mesh& mesh, const geometry::Point& axis, const std::string& text) {
    const auto region = std::ranges::find(mesh.regions, text, &geometry::Region::name);
    if (region != mesh.regions.end()) return points_of(mesh, *region);
    const auto colon = std::min(text.find(':'), text.size());
    double from = 0.0, to = 0.0;
    if (!geometry::formats::read_number(std::string_view(text).substr(0, colon), from) ||
        colon == text.size() ||
        !geometry::formats::read_number(std::string_view(text).substr(colon + 1), to) ||
        !(from >= 0.0 && from < to && to <= 1.0)) {
        std::string names;
        for (const auto& known : mesh.regions) names += (names.empty() ? "" : ", ") + known.name;
        return Problem{
            "E-INPUT",
            std::format("\"{}\" is not a region of this mesh, and not two shares of its length", text),
            names.empty() ? "Use shares such as 0:0.25" : "Use shares such as 0:0.25, or one of: " + names};
    }
    return geometry::select_along(mesh.points, axis, from, to);
}

}  // namespace

Outcome<FibreFile> fibre_file(const Mesh& mesh, const std::string& start, const std::string& end) {
    const auto axis = geometry::long_axis(mesh.points);
    const auto first = find_end(mesh, axis, start), last = find_end(mesh, axis, end);
    if (!first) return first.problem();
    if (!last) return last.problem();
    const auto fibres = geometry::make_fibres(mesh, first.value(), last.value());
    if (!fibres) return fibres.problem();
    FibreFile result;
    result.elements = fibres.value().size();
    std::vector<double> flat;
    for (const auto& f : fibres.value()) {
        flat.insert(flat.end(), f.begin(), f.end());
        const double angle =
            std::acos(std::min(1.0, std::abs(geometry::dot(f, axis))));  // both ways are one line
        result.mean_angle_rad += angle / static_cast<double>(result.elements);
        result.largest_angle_rad = std::max(result.largest_angle_rad, angle);
    }
    const auto metre = units::parse_unit("m");
    auto text = geometry::formats::write_vtu(mesh, {{"fibres", false, 3, std::move(flat)}},
                                             geometry::unit_note(metre.value()));
    if (!text) return text.problem();
    result.vtu = std::move(text.value());
    return result;
}

}  // namespace matrix::commands
