#include "core/geometry/selection/region.hpp"

#include <algorithm>
#include <format>
#include <set>

namespace matrix::geometry {
namespace {

std::size_t corners_of(RegionKind kind) {
    return kind == RegionKind::kFaces ? 3 : kind == RegionKind::kVolume ? 4 : 1;
}

template <class Corners>
Corners moved(Corners corners, std::size_t by) {
    for (auto& corner : corners) corner += static_cast<std::int32_t>(by);
    return corners;
}

Place place_of(RegionKind kind, const std::vector<std::int32_t>& chosen, const Selectable& shape,
               std::size_t first_point, std::size_t first_tet) {
    Place place{.kind = kind, .points = {}, .faces = {}, .tets = {}};
    std::set<std::int32_t> points;
    for (const auto one : chosen) {
        const auto i = static_cast<std::size_t>(one);
        if (kind == RegionKind::kFaces) {
            place.faces.push_back(moved(shape.skin[i], first_point));
            points.insert(place.faces.back().begin(), place.faces.back().end());
        } else if (kind == RegionKind::kVolume) {
            place.tets.push_back(one + static_cast<std::int32_t>(first_tet));
            for (const auto corner : moved(shape.tets[i], first_point)) points.insert(corner);
        } else {
            points.insert(one + static_cast<std::int32_t>(first_point));
        }
    }
    place.points.assign(points.begin(), points.end());
    return place;
}

Place whole_part(const Selectable& shape, std::size_t first_point, std::size_t first_tet) {
    const auto all = select_by_rule(shape, RegionKind::kVolume, {SelectRule{}});
    auto place = place_of(RegionKind::kVolume, all, shape, first_point, first_tet);
    for (const auto& face : shape.skin) place.faces.push_back(moved(face, first_point));
    return place;
}

}  // namespace

NamedRegion make_region(std::string name, RegionKind kind, std::vector<SelectRule> rules,
                        const Selectable& shape) {
    NamedRegion region{.name = std::move(name), .kind = kind, .rules = std::move(rules)};
    region.patch.kind = kind;
    if (std::ranges::any_of(region.rules, is_picked)) {
        region.patch = patch_of(shape, kind, select_by_rule(shape, kind, region.rules));
    }
    return region;
}

Json as_json(const NamedRegion& region) {
    Json rules = Json::array();
    for (const auto& rule : region.rules) rules.push_back(as_json(rule));
    Json all{{"format", 1}, {"region", region.name}, {"kind", name_of(region.kind)}, {"rules", rules}};
    if (region.patch.pieces.empty()) return all;
    Json pieces = Json::array();
    for (const auto& piece : region.patch.pieces) {
        Json numbers = Json::array();
        for (const auto& corner : piece) {
            for (const double value : corner) numbers.push_back(value);
        }
        pieces.push_back(std::move(numbers));
    }
    all["corners_m"] = std::move(pieces);
    return all;
}

Outcome<NamedRegion> read_region(const Json& content) {
    const Problem damaged{"E-FORMAT", "The file of the region is damaged", "Name the region again"};
    if (!content.is_object() || !content.value("region", Json()).is_string() ||
        !content.value("kind", Json()).is_string() || !content.value("rules", Json()).is_array()) {
        return damaged;
    }
    const auto kind = read_region_kind(content["kind"]);
    if (!kind) return kind.problem();
    NamedRegion region{.name = content["region"], .kind = kind.value(), .rules = {}};
    region.patch.kind = region.kind;
    for (const auto& one : content["rules"]) {
        auto rule = read_rule(one);
        if (!rule) return rule.problem();
        region.rules.push_back(std::move(rule.value()));
    }
    const auto corners = corners_of(region.kind);
    for (const auto& numbers : content.value("corners_m", Json::array())) {
        const bool whole = numbers.is_array() && numbers.size() == 3 * corners &&
                           std::ranges::all_of(numbers, [](const Json& one) { return one.is_number(); });
        if (!whole) return damaged;
        std::vector<Point> piece(corners);
        for (std::size_t i = 0; i < 3 * corners; ++i) piece[i / 3][i % 3] = numbers[i].get<double>();
        region.patch.pieces.push_back(std::move(piece));
    }
    return region;
}

Matched find_region(const NamedRegion& region, const Selectable& shape) {
    if (!region.patch.pieces.empty()) return match_region(region.patch, shape);
    auto chosen = select_by_rule(shape, region.kind, region.rules);
    const double share = chosen.empty() ? 0.0 : 1.0;
    return {std::move(chosen), share, {}};
}

std::optional<Problem> judge(const std::string& name, const Matched& found) {
    if (found.chosen.empty()) {
        return Problem{"E-MESH", std::format("The region \"{}\" is not on this mesh", name),
                       "Name it again on the new shape"};
    }
    if (found.share > 0.95) return std::nullopt;
    std::string text = std::format("Only {:.0f} % of the region \"{}\" was found", 100.0 * found.share, name);
    if (!found.lost.empty()) {
        const auto& at = found.lost.front();
        text += std::format(". Nothing fits near {:.4g}, {:.4g}, {:.4g} mm", 1e3 * at[0], 1e3 * at[1],
                            1e3 * at[2]);
    }
    return Problem{"E-MESH", std::move(text), "Look at it, and name it again if it is wrong"};
}

Outcome<JoinedParts> join_parts(std::vector<PartToJoin> parts) {
    JoinedParts all;
    for (auto& part : parts) {
        if (!part.mesh.middles.empty()) {
            return Problem{"E-MESH",
                           std::format("The mesh of {} has points in the middle of edges", part.name),
                           "A study with several parts takes only plain four-sided elements so far"};
        }
        const auto first_point = all.mesh.points.size(), first_tet = all.mesh.tets.size();
        const auto shape = Selectable::from(part.mesh);
        all.parts.push_back(
            {part.name, first_point, part.mesh.points.size(), first_tet, part.mesh.tets.size()});
        all.places[part.name] = whole_part(shape, first_point, first_tet);
        for (const auto& region : part.regions) {
            const auto found = find_region(region, shape);
            if (auto problem = judge(region.name, found)) {
                if (found.chosen.empty()) return *problem;
                all.warnings.push_back(std::move(*problem));
            }
            all.places[region.name] = place_of(region.kind, found.chosen, shape, first_point, first_tet);
        }
        all.mesh.points.insert(all.mesh.points.end(), part.mesh.points.begin(), part.mesh.points.end());
        for (const auto& tet : part.mesh.tets) all.mesh.tets.push_back(moved(tet, first_point));
    }
    return all;
}

}  // namespace matrix::geometry
