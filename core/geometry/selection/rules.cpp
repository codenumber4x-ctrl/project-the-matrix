#include "core/geometry/selection/rules.hpp"

#include <algorithm>
#include <format>
#include <iterator>
#include <limits>
#include <map>
#include <set>

#include "core/commands/closest.hpp"
#include "core/geometry/mesh/quality.hpp"
#include "core/geometry/selection/nearest.hpp"

namespace matrix::geometry {
namespace {

using Numbers = std::vector<std::int32_t>;

std::array<Point, 3> corners(const Selectable& shape, std::int32_t face) {
    const auto& t = shape.skin[static_cast<std::size_t>(face)];
    const auto at = [&](std::int32_t i) { return shape.points[static_cast<std::size_t>(i)]; };
    return {at(t[0]), at(t[1]), at(t[2])};
}

std::vector<Point> places_of(const Selectable& shape, RegionKind kind, std::int32_t piece) {
    const auto i = static_cast<std::size_t>(piece);
    const auto places = [&](const auto& numbers) {
        std::vector<Point> list;
        for (const auto number : numbers) list.push_back(shape.points[static_cast<std::size_t>(number)]);
        return list;
    };
    if (kind == RegionKind::kPoints) return {shape.points[i]};
    return kind == RegionKind::kFaces ? places(shape.skin[i]) : places(shape.tets[i]);
}

std::int32_t count_of(const Selectable& shape, RegionKind kind) {
    return static_cast<std::int32_t>(kind == RegionKind::kPoints  ? shape.points.size()
                                     : kind == RegionKind::kFaces ? shape.skin.size()
                                                                  : shape.tets.size());
}

bool is_inside(const Point& p, const SelectRule& rule) {
    if (rule.by == "ball") return length(p - rule.place) <= rule.distance_m;
    if (rule.by == "plane") return std::abs(dot(p - rule.place, rule.direction)) <= rule.distance_m;
    if (rule.by == "along") {
        const double height = dot(p, rule.direction);
        return height >= rule.low_m && height <= rule.high_m;
    }
    for (std::size_t axis = 0; axis < 3; ++axis) {
        if (p[axis] < rule.low[axis] || p[axis] > rule.high[axis]) return false;
    }
    return true;
}

std::int32_t nearest(const Selectable& shape, RegionKind kind, const Point& place) {
    std::int32_t best = -1;
    double distance = std::numeric_limits<double>::infinity();
    for (std::int32_t i = 0; i < count_of(shape, kind); ++i) {
        const double here = kind == RegionKind::kFaces ? length(place - nearest_on(corners(shape, i), place))
                                                       : length(place - middle_of(places_of(shape, kind, i)));
        if (here < distance) distance = here, best = i;
    }
    return best;
}

/// The faces that share an edge, for each face.
std::vector<Numbers> neighbours_of(const std::vector<Triangle>& skin) {
    std::map<std::pair<std::int32_t, std::int32_t>, Numbers> edges;
    for (std::size_t f = 0; f < skin.size(); ++f) {
        for (std::size_t c = 0; c < 3; ++c) {
            const auto a = skin[f][c], b = skin[f][(c + 1) % 3];
            edges[{std::min(a, b), std::max(a, b)}].push_back(static_cast<std::int32_t>(f));
        }
    }
    std::vector<Numbers> all(skin.size());
    for (const auto& [edge, faces] : edges) {
        for (const auto a : faces) {
            for (const auto b : faces) {
                if (a != b) all[static_cast<std::size_t>(a)].push_back(b);
            }
        }
    }
    return all;
}

/// `from_first`: compared with the first face, and not from face to face.
Numbers grow(const Selectable& shape, const Point& place, double angle_rad, bool from_first) {
    const auto start = nearest(shape, RegionKind::kFaces, place);
    if (start < 0) return {};
    const auto neighbours = neighbours_of(shape.skin);
    const double least = std::cos(angle_rad);
    std::set<std::int32_t> found{start};
    Numbers edge{start};
    const Point first = normal_of(corners(shape, start));
    while (!edge.empty()) {
        const auto face = edge.back();
        edge.pop_back();
        const Point here = from_first ? first : normal_of(corners(shape, face));
        for (const auto next : neighbours[static_cast<std::size_t>(face)]) {
            if (dot(here, normal_of(corners(shape, next))) >= least && found.insert(next).second) {
                edge.push_back(next);
            }
        }
    }
    return {found.begin(), found.end()};
}

Numbers looking_there(const Selectable& shape, const SelectRule& rule) {
    Numbers faces;
    for (std::int32_t f = 0; f < count_of(shape, RegionKind::kFaces); ++f) {
        if (dot(normal_of(corners(shape, f)), rule.direction) >= std::cos(rule.angle_rad)) faces.push_back(f);
    }
    return faces;
}

Numbers points_of(const Selectable& shape, const Numbers& faces) {
    std::set<std::int32_t> points;
    for (const auto face : faces) {
        const auto& corners = shape.skin[static_cast<std::size_t>(face)];
        points.insert(corners.begin(), corners.end());
    }
    return {points.begin(), points.end()};
}

/// In rising order. Rules for the skin give no volume.
Numbers chosen_by(const Selectable& shape, RegionKind kind, const SelectRule& rule) {
    if (rule.by == "place") {
        const auto one = nearest(shape, kind, rule.place);
        return one < 0 ? Numbers{} : Numbers{one};
    }
    if (rule.by == "side" || rule.by == "grow" || rule.by == "patch") {
        if (kind == RegionKind::kVolume) return {};
        const auto faces = rule.by == "side" ? looking_there(shape, rule)
                                             : grow(shape, rule.place, rule.angle_rad, rule.by == "patch");
        return kind == RegionKind::kFaces ? faces : points_of(shape, faces);
    }
    Numbers chosen;
    for (std::int32_t i = 0; i < count_of(shape, kind); ++i) {
        if (rule.by == "all" || std::ranges::all_of(places_of(shape, kind, i),
                                                    [&](const Point& p) { return is_inside(p, rule); }))
            chosen.push_back(i);
    }
    return chosen;
}

const std::map<std::string, std::vector<std::string>>& fields_of_rules() {
    static const std::map<std::string, std::vector<std::string>> all{
        {"all", {}},
        {"side", {"direction", "angle_rad"}},
        {"plane", {"place", "direction", "distance_m"}},
        {"along", {"direction", "low_m", "high_m"}},
        {"box", {"low", "high"}},
        {"ball", {"place", "distance_m"}},
        {"grow", {"place", "angle_rad"}},
        {"patch", {"place", "angle_rad"}},
        {"place", {"place"}}};
    return all;
}

struct Slots {
    std::map<std::string, Point SelectRule::*> points{{"place", &SelectRule::place},
                                                      {"direction", &SelectRule::direction},
                                                      {"low", &SelectRule::low},
                                                      {"high", &SelectRule::high}};
    std::map<std::string, double SelectRule::*> numbers{{"distance_m", &SelectRule::distance_m},
                                                        {"angle_rad", &SelectRule::angle_rad},
                                                        {"low_m", &SelectRule::low_m},
                                                        {"high_m", &SelectRule::high_m}};
};
const Slots kSlots;

bool is_point(const Json& value) {
    return value.is_array() && value.size() == 3 &&
           std::ranges::all_of(value, [](const Json& one) { return one.is_number(); });
}

}  // namespace

Outcome<SelectRule> read_rule(const Json& rule) {
    const auto wrong = [](std::string text, std::string fix) {
        return Problem{"E-INPUT", std::move(text), std::move(fix)};
    };
    std::vector<std::string> known;
    for (const auto& [name, fields] : fields_of_rules()) known.push_back(name);
    const auto by = rule.is_object() && rule.contains("by") && rule["by"].is_string()
                        ? rule["by"].get<std::string>()
                        : std::string();
    const auto about = fields_of_rules().find(by);
    if (about == fields_of_rules().end()) {
        return wrong(std::format("There is no rule \"{}\"{}", by, did_you_mean(by, known)),
                     "Use all, side, plane, along, box, ball, grow, patch, or place");
    }
    SelectRule read;
    read.by = by;
    for (const auto& name : about->second) {
        const auto value = rule.find(name);
        if (const auto slot = kSlots.points.find(name); slot != kSlots.points.end()) {
            if (value == rule.end() || !is_point(*value)) {
                return wrong(std::format("The rule {} needs {} as three numbers", by, name),
                             "Such as [0, 0, 1]. Places are in metres");
            }
            for (std::size_t i = 0; i < 3; ++i) (read.*slot->second)[i] = (*value)[i].get<double>();
        } else {
            if (value == rule.end() || !value->is_number()) {
                return wrong(std::format("The rule {} needs {} as a number", by, name),
                             "Give it in SI units");
            }
            read.*kSlots.numbers.at(name) = value->get<double>();
        }
    }
    if (std::ranges::find(about->second, "direction") != about->second.end()) {
        const double size = length(read.direction);
        if (!(size > 0.0)) return wrong("A direction of no length", "Give a direction such as [0, 0, 1]");
        read.direction = (1.0 / size) * read.direction;
    }
    read.take_away = rule.contains("take_away") && rule["take_away"] == true;
    return read;
}

Json as_json(const SelectRule& rule) {
    Json out{{"by", rule.by}};
    for (const auto& name : fields_of_rules().at(rule.by)) {
        if (const auto slot = kSlots.points.find(name); slot != kSlots.points.end()) {
            out[name] = rule.*slot->second;
        } else {
            out[name] = rule.*kSlots.numbers.at(name);
        }
    }
    if (rule.take_away) out["take_away"] = true;
    return out;
}

bool is_picked(const SelectRule& rule) {
    return rule.by == "grow" || rule.by == "patch" || rule.by == "place";
}

Outcome<RegionKind> read_region_kind(const std::string& name) {
    if (name == "faces") return RegionKind::kFaces;
    if (name == "points") return RegionKind::kPoints;
    if (name == "volume") return RegionKind::kVolume;
    return Problem{"E-INPUT", std::format("A region is not made of \"{}\"", name),
                   "Use faces, points, or volume"};
}

std::string name_of(RegionKind kind) {
    return kind == RegionKind::kFaces ? "faces" : kind == RegionKind::kPoints ? "points" : "volume";
}

Selectable Selectable::from(const Mesh& mesh) { return {mesh.points, surface_of(mesh).triangles, mesh.tets}; }
Selectable Selectable::from(const Surface& surface) { return {surface.points, surface.triangles, {}}; }

std::vector<std::int32_t> select_by_rule(const Selectable& shape, RegionKind kind,
                                         const std::vector<SelectRule>& rules) {
    Numbers all;
    for (const auto& rule : rules) {
        const auto now = chosen_by(shape, kind, rule);
        Numbers next;
        if (rule.take_away) {
            std::ranges::set_difference(all, now, std::back_inserter(next));
        } else {
            std::ranges::set_union(all, now, std::back_inserter(next));
        }
        all = std::move(next);
    }
    return all;
}

Patch patch_of(const Selectable& shape, RegionKind kind, const std::vector<std::int32_t>& chosen) {
    Patch patch{kind, {}};
    for (const auto piece : chosen) patch.pieces.push_back(places_of(shape, kind, piece));
    return patch;
}

double area_of(const Selectable& shape, const std::vector<std::int32_t>& faces) {
    double area = 0.0;
    for (const auto face : faces) {
        const auto [a, b, c] = corners(shape, face);
        area += 0.5 * length(cross(b - a, c - a));
    }
    return area;
}

}  // namespace matrix::geometry
