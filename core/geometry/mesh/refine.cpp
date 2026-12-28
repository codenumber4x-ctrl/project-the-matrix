#include "core/geometry/mesh/refine.hpp"

#include <algorithm>

#include "core/geometry/mesh/quality.hpp"

namespace matrix::geometry {

Mesh add_middle_points(const Mesh& mesh) {
    struct Edge {
        std::int32_t low, high;
        std::size_t tet, place;
    };
    std::vector<Edge> edges;
    edges.reserve(6 * mesh.tets.size());
    for (std::size_t n = 0; n < mesh.tets.size(); ++n) {
        for (std::size_t e = 0; e < 6; ++e) {
            const auto [low, high] =
                std::minmax({mesh.tets[n][tet_edges[e][0]], mesh.tets[n][tet_edges[e][1]]});
            edges.push_back({low, high, n, e});
        }
    }
    const auto ends = [](const Edge& edge) { return std::pair(edge.low, edge.high); };
    std::ranges::sort(edges, {}, ends);

    Mesh curved{mesh.points, mesh.tets, mesh.regions, {}};
    curved.middles.resize(mesh.tets.size());
    for (std::size_t i = 0; i < edges.size(); ++i) {
        if (i == 0 || ends(edges[i]) != ends(edges[i - 1])) {
            curved.points.push_back(0.5 * (mesh.points[static_cast<std::size_t>(edges[i].low)] +
                                           mesh.points[static_cast<std::size_t>(edges[i].high)]));
        }
        curved.middles[edges[i].tet][edges[i].place] = static_cast<std::int32_t>(curved.points.size() - 1);
    }
    return curved;
}

Mesh halve_elements(const Mesh& mesh) {
    // The eight-sided middle of an element is cut into four around one of three diagonals. Each line gives a
    // diagonal, and then the other four points in their order around it.
    constexpr std::array<std::array<std::size_t, 6>, 3> cuts{
        {{0, 5, 1, 2, 3, 4}, {1, 3, 0, 2, 5, 4}, {2, 4, 0, 1, 5, 3}}};
    // The three edges that meet at each corner.
    constexpr std::array<std::array<std::size_t, 3>, 4> at_corner{
        {{0, 2, 3}, {0, 1, 4}, {1, 2, 5}, {3, 4, 5}}};

    const Mesh curved = add_middle_points(mesh);
    Mesh fine{curved.points, {}, {}, {}};
    fine.tets.reserve(8 * mesh.tets.size());
    const auto add = [&](Tet tet) {
        fine.tets.push_back(tet);
        if (volume_of(fine, fine.tets.size() - 1) < 0.0) std::swap(fine.tets.back()[0], fine.tets.back()[1]);
    };
    for (std::size_t n = 0; n < mesh.tets.size(); ++n) {
        const auto& m = curved.middles[n];
        for (std::size_t c = 0; c < 4; ++c) {
            add({mesh.tets[n][c], m[at_corner[c][0]], m[at_corner[c][1]], m[at_corner[c][2]]});
        }
        // The shortest diagonal gives the best shapes.
        const auto& cut = std::ranges::min(cuts, {}, [&](const auto& c) {
            return length(fine.points[static_cast<std::size_t>(m[c[0]])] -
                          fine.points[static_cast<std::size_t>(m[c[1]])]);
        });
        for (std::size_t i = 0; i < 4; ++i)
            add({m[cut[0]], m[cut[1]], m[cut[2 + i]], m[cut[2 + (i + 1) % 4]]});
    }
    return fine;
}

}  // namespace matrix::geometry
