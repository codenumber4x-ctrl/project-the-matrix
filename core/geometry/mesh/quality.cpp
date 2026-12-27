#include "core/geometry/mesh/quality.hpp"

#include <algorithm>

namespace matrix::geometry {
namespace {

Point at(const Mesh& mesh, std::int32_t i) { return mesh.points[static_cast<std::size_t>(i)]; }

}  // namespace

double volume_of(const Mesh& mesh, std::size_t tet) {
    const auto& t = mesh.tets[tet];
    const Point a = at(mesh, t[0]);
    return dot(cross(at(mesh, t[1]) - a, at(mesh, t[2]) - a), at(mesh, t[3]) - a) / 6.0;
}

Quality check_quality(const Mesh& mesh) {
    Quality quality;
    for (std::size_t n = 0; n < mesh.tets.size(); ++n) {
        const auto& t = mesh.tets[n];
        const double volume = volume_of(mesh, n);
        quality.volume_m3 += volume;
        double edges = 0.0;
        for (std::size_t i = 0; i < 4; ++i) {
            for (std::size_t j = i + 1; j < 4; ++j) {
                const Point edge = at(mesh, t[j]) - at(mesh, t[i]);
                edges += dot(edge, edge);
            }
        }
        if (volume <= 0.0) quality.inverted.push_back(n);
        const double shape = volume > 0.0 ? 12.0 * std::cbrt(9.0 * volume * volume) / edges : 0.0;
        if (shape < quality.worst_shape) quality.worst_shape = shape, quality.worst = n;
    }
    return quality;
}

Surface surface_of(const Mesh& mesh) {
    struct Face {
        Triangle sorted, seen_from_outside;
    };
    std::vector<Face> faces;
    faces.reserve(4 * mesh.tets.size());
    for (const auto& t : mesh.tets) {
        for (const Triangle& face : {Triangle{t[0], t[2], t[1]}, Triangle{t[0], t[1], t[3]},
                                     Triangle{t[1], t[2], t[3]}, Triangle{t[2], t[0], t[3]}}) {
            Triangle sorted = face;
            std::ranges::sort(sorted);
            faces.push_back({sorted, face});
        }
    }
    std::ranges::sort(faces, {}, &Face::sorted);
    Surface surface;
    surface.points = mesh.points;
    for (std::size_t i = 0; i < faces.size();) {
        std::size_t end = i;
        while (end < faces.size() && faces[end].sorted == faces[i].sorted) ++end;
        if (end - i == 1) surface.triangles.push_back(faces[i].seen_from_outside);
        i = end;
    }
    return surface;
}

}  // namespace matrix::geometry
