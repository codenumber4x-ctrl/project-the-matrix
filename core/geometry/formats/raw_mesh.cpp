#include "core/geometry/formats/raw_mesh.hpp"

#include <algorithm>
#include <limits>
#include <optional>
#include <unordered_map>

#include "core/geometry/formats/text.hpp"
#include "core/geometry/mesh/quality.hpp"

namespace matrix::geometry::formats {
namespace {

using Places = std::unordered_map<Number, std::int32_t>;

struct Points {
    std::vector<Point> list;
    Places place;
};

Outcome<Points> read_points(const RawMesh& raw, const std::string& file) {
    if (raw.nodes.size() > std::size_t{std::numeric_limits<std::int32_t>::max()}) {
        return damaged(file, "it has too many points");
    }
    Points points;
    points.list.reserve(raw.nodes.size());
    points.place.reserve(raw.nodes.size());
    for (const auto& node : raw.nodes) {
        if (!finite(node.place)) return damaged(file, std::format("point {} is not a place", node.number));
        if (!points.place.try_emplace(node.number, static_cast<std::int32_t>(points.list.size())).second) {
            return damaged(file, std::format("two points have the number {}", node.number));
        }
        points.list.push_back(node.place);
    }
    return points;
}

template <std::size_t Corners>
Outcome<std::array<std::int32_t, Corners>> corners_of(const std::array<Number, Corners>& numbers,
                                                      const Places& place, const std::string& file) {
    std::array<std::int32_t, Corners> corners{};
    for (std::size_t c = 0; c < Corners; ++c) {
        const auto found = place.find(numbers[c]);
        if (found == place.end()) {
            return damaged(file, std::format("point {} is used, but not in the file", numbers[c]));
        }
        corners[c] = found->second;
    }
    return corners;
}

std::optional<Problem> find_unusable(const RawMesh& raw, const std::string& file) {
    if (raw.unusable.empty()) return std::nullopt;
    std::string list;
    for (const auto& [kind, count] : raw.unusable) {
        list += std::format("{}{} elements of {}", list.empty() ? "" : ", ", count, kind);
    }
    return Problem{"E-READ", std::format("{} holds {}, which cannot be used yet", file, list),
                   "Only solids of elements with four corners can be read. Mesh it that way"};
}

/// Sorted corners, to find a face whichever way it was written.
Triangle sorted(Triangle t) {
    std::ranges::sort(t);
    return t;
}

/// Fills in the regions. Faces on the skin are turned outwards, as pressure on them needs.
std::optional<Problem> add_regions(const RawMesh& raw, const Places& place, Mesh& mesh,
                                   const std::string& file) {
    if (raw.groups.empty()) return std::nullopt;
    std::unordered_map<Number, std::size_t> tets;
    std::unordered_multimap<Number, std::size_t> triangles;  // a face with more corners became several
    for (std::size_t i = 0; i < raw.tets.size(); ++i) tets.try_emplace(raw.tets[i].number, i);
    for (std::size_t i = 0; i < raw.triangles.size(); ++i) triangles.emplace(raw.triangles[i].number, i);
    std::map<Triangle, Triangle> skin;
    const auto outwards = [&](const Triangle& face) {
        if (skin.empty()) {
            for (const auto& t : surface_of(mesh).triangles) skin.try_emplace(sorted(t), t);
        }
        const auto found = skin.find(sorted(face));
        return found == skin.end() ? face : found->second;
    };
    for (const auto& group : raw.groups) {
        Region region{.name = group.name, .tets = {}, .faces = {}, .points = {}};
        for (const auto number : group.elements) {
            const auto [face, last_face] = triangles.equal_range(number);
            if (const auto tet = tets.find(number); tet != tets.end()) {
                region.tets.push_back(static_cast<std::int32_t>(tet->second));
            } else if (face == last_face) {
                return damaged(file, std::format("region {} names element {}, which is not in the file",
                                                 group.name, number));
            }
            for (auto next = face; next != last_face; ++next) {
                const auto corners = corners_of(raw.triangles[next->second].corners, place, file);
                if (!corners) return corners.problem();
                region.faces.push_back(outwards(corners.value()));
            }
        }
        for (const auto& numbers : group.faces) {
            const auto corners = corners_of(numbers, place, file);
            if (!corners) return corners.problem();
            region.faces.push_back(outwards(corners.value()));
        }
        for (const auto& [number, opposite] : group.sides) {
            const auto tet = tets.find(number);
            if (tet == tets.end()) {
                return damaged(file, std::format("region {} names a side of element {}, which is not a solid "
                                                 "element of the file",
                                                 group.name, number));
            }
            const auto& corners = raw.tets[tet->second].corners;
            const auto& side = kSides.at(static_cast<std::size_t>(opposite));
            const auto face =
                corners_of(std::array{corners[side[0]], corners[side[1]], corners[side[2]]}, place, file);
            if (!face) return face.problem();
            region.faces.push_back(outwards(face.value()));
        }
        for (const auto number : group.points) {
            const auto found = place.find(number);
            if (found == place.end()) {
                return damaged(file, std::format("region {} names point {}, which is not in the file",
                                                 group.name, number));
            }
            region.points.push_back(found->second);
        }
        mesh.regions.push_back(std::move(region));
    }
    return std::nullopt;
}

}  // namespace

RawMesh::Group& RawMesh::group(const std::string& name) {
    const auto found = std::ranges::find(groups, name, &Group::name);
    if (found != groups.end()) return *found;
    return groups.emplace_back(Group{.name = name, .elements = {}, .points = {}, .faces = {}, .sides = {}});
}

Outcome<Mesh> to_mesh(const RawMesh& raw, const std::string& file) {
    if (const auto problem = find_unusable(raw, file)) return *problem;
    if (raw.tets.empty()) {
        return Problem{"E-READ", std::format("{} holds no solid elements", file),
                       "Mesh the inside of the shape too"};
    }
    auto points = read_points(raw, file);
    if (!points) return points.problem();
    Mesh mesh;
    mesh.points = std::move(points.value().list);
    mesh.tets.reserve(raw.tets.size());
    for (const auto& tet : raw.tets) {
        const auto corners = corners_of(tet.corners, points.value().place, file);
        if (!corners) return corners.problem();
        mesh.tets.push_back(corners.value());
    }
    // Some programs number corners the other way round. Turning all of them keeps single faults visible.
    if (check_quality(mesh).volume_m3 < 0.0) {
        for (auto& t : mesh.tets) std::swap(t[1], t[2]);
    }
    if (const auto problem = add_regions(raw, points.value().place, mesh, file)) return *problem;
    return mesh;
}

Outcome<Surface> to_surface(const RawMesh& raw, const std::string& file) {
    if (const auto problem = find_unusable(raw, file)) return *problem;
    auto points = read_points(raw, file);
    if (!points) return points.problem();
    Surface surface;
    surface.points = std::move(points.value().list);
    for (const auto& triangle : raw.triangles) {
        const auto corners = corners_of(triangle.corners, points.value().place, file);
        if (!corners) return corners.problem();
        surface.triangles.push_back(corners.value());
    }
    return surface;
}

}  // namespace matrix::geometry::formats
