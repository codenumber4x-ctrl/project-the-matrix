#pragma once

#include <map>

#include "core/geometry/selection/rules.hpp"

namespace matrix::geometry {

/// A named place on a part, as the project keeps it. It names no points of a mesh, so it lasts when the part
/// is meshed again.
struct NamedRegion {
    std::string name;
    RegionKind kind = RegionKind::kFaces;
    std::vector<SelectRule> rules;
    Patch patch{};  ///< where it was. Only when a rule was picked by hand
};

/// Keeps the place too if a rule was picked by hand.
NamedRegion make_region(std::string name, RegionKind kind, std::vector<SelectRule> rules,
                        const Selectable& shape);
/// The content of a file in regions/.
Json as_json(const NamedRegion& region);
Outcome<NamedRegion> read_region(const Json& content);
/// On any mesh of its part. Rules are asked again, and what was picked by hand is found by its place.
Matched find_region(const NamedRegion& region, const Selectable& shape);

/// The points, faces, and elements of a region or part in a joined mesh.
struct Place {
    RegionKind kind = RegionKind::kFaces;
    std::vector<std::int32_t> points;  ///< in rising order
    std::vector<Triangle> faces;       ///< of a region of faces, or the whole skin of a part
    std::vector<std::int32_t> tets;    ///< of a region of volume, or of a part
};

/// Several parts in one mesh, for a solver. Parts do not share points.
struct JoinedParts {
    struct Part {
        std::string name;
        std::size_t first_point = 0, points = 0, first_tet = 0, tets = 0;
    };
    Mesh mesh;
    std::vector<Part> parts;
    std::map<std::string, Place> places;  ///< by the name of the part or region
    std::vector<Problem> warnings;        ///< regions of which only a piece was found
};

struct PartToJoin {
    std::string name;
    Mesh mesh;  ///< in metres
    std::vector<NamedRegion> regions;
};
/// E-MESH if a region is not found at all.
Outcome<JoinedParts> join_parts(std::vector<PartToJoin> parts);

/// Says how much of a region was found again, if it is less than nearly all.
std::optional<Problem> judge(const std::string& name, const Matched& found);

}  // namespace matrix::geometry
