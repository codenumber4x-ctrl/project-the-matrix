#pragma once

#include <string>
#include <vector>

#include "core/commands/command.hpp"
#include "core/geometry/shapes.hpp"

namespace matrix::geometry {

/// One rule of a selection, in SI units. Which fields count depends on `by`:
///   all    everything
///   side   faces that look along `direction`, up to `angle_rad` away from it
///   plane  within `distance_m` of the plane through `place` across `direction`
///   along  between `low_m` and `high_m`, measured along `direction` from the origin
///   box    inside the box from `low` to `high`
///   ball   within `distance_m` of `place`
///   grow   the face at `place`, and its neighbours while the skin bends less than `angle_rad` at each edge
///   patch  the face at `place`, and those around it that look up to `angle_rad` away from it
///   place  the face, element, or point nearest to `place`
struct SelectRule {
    std::string by = "all";
    Point place{}, direction{}, low{}, high{};
    double distance_m = 0.0, angle_rad = 0.0, low_m = 0.0, high_m = 0.0;
    bool take_away = false;  ///< it removes from what the rules before it have chosen
};

/// Reads {by: side, direction: [0, 0, 1], angle_rad: 0.5}. E-INPUT names what is wrong.
Outcome<SelectRule> read_rule(const Json& rule);
Json as_json(const SelectRule& rule);
/// A place picked by hand cannot be asked again of another mesh, so its faces are found again by place.
bool is_picked(const SelectRule& rule);

/// What a region is made of.
enum class RegionKind { kFaces, kPoints, kVolume };
Outcome<RegionKind> read_region_kind(const std::string& name);
std::string name_of(RegionKind kind);

/// A shape to select from: a skin, and its solid elements when it has them.
struct Selectable {
    std::vector<Point> points;
    std::vector<Triangle> skin;  ///< by numbers of points, seen from outside
    std::vector<Tet> tets;

    static Selectable from(const Mesh& mesh);
    static Selectable from(const Surface& surface);
};

/// Numbers of triangles of the skin, of points, or of elements, in rising order.
std::vector<std::int32_t> select_by_rule(const Selectable& shape, RegionKind kind,
                                         const std::vector<SelectRule>& rules);

/// Where a region is, apart from any mesh. Each piece has 3 corners for a face, 4 for an element, and 1 for a
/// point.
struct Patch {
    RegionKind kind = RegionKind::kFaces;
    std::vector<std::vector<Point>> pieces;
};
Patch patch_of(const Selectable& shape, RegionKind kind, const std::vector<std::int32_t>& chosen);

/// The same region on another mesh of the part, found by place and direction.
struct Matched {
    std::vector<std::int32_t> chosen;
    double share = 0.0;       ///< of the old area, volume, or points that was found again
    std::vector<Point> lost;  ///< some places where nothing fits, the largest first
};
Matched match_region(const Patch& old, const Selectable& shape);

double area_of(const Selectable& shape, const std::vector<std::int32_t>& faces);

}  // namespace matrix::geometry
