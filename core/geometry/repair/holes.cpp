#include "core/geometry/repair/holes.hpp"

#include <algorithm>
#include <limits>
#include <map>
#include <set>

namespace matrix::geometry {
namespace {

using Edge = std::pair<std::int32_t, std::int32_t>;
constexpr std::size_t kMostCorners = 400;  // the search grows with the third power

}  // namespace

std::vector<Hole> find_holes(const Surface& surface) {
    std::map<Edge, std::pair<int, std::size_t>> uses;  // how often, and by which triangle
    for (std::size_t i = 0; i < surface.triangles.size(); ++i) {
        const auto& t = surface.triangles[i];
        for (std::size_t c = 0; c < 3; ++c) {
            auto& use = uses[std::minmax(t[c], t[(c + 1) % 3])];
            ++use.first;
            use.second = i;
        }
    }
    // The patch runs along each open edge the other way round.
    std::multimap<std::int32_t, std::pair<std::int32_t, std::size_t>> next;
    for (const auto& [edge, use] : uses) {
        if (use.first != 1) continue;
        const auto& t = surface.triangles[use.second];
        for (std::size_t c = 0; c < 3; ++c) {
            const auto a = t[c], b = t[(c + 1) % 3];
            if (Edge(std::minmax(a, b)) == edge) next.emplace(b, std::pair(a, use.second));
        }
    }
    std::vector<Hole> holes;
    while (!next.empty()) {
        std::vector<std::int32_t> path{next.begin()->first};
        std::size_t neighbour = 0;
        while (true) {
            const auto step = next.find(path.back());
            if (step == next.end()) break;  // not a closed rim
            const auto corner = step->second.first;
            neighbour = step->second.second;
            next.erase(step);
            const auto met = std::ranges::find(path, corner);  // two holes may share a corner
            if (met == path.end()) {
                path.push_back(corner);
                continue;
            }
            Hole hole{.corners = {met, path.end()}, .neighbour = neighbour};
            path.erase(met + 1, path.end());
            Point low = surface.points[static_cast<std::size_t>(corner)], high = low;
            for (const auto i : hole.corners) {
                const auto& p = surface.points[static_cast<std::size_t>(i)];
                for (std::size_t x = 0; x < 3; ++x)
                    low[x] = std::min(low[x], p[x]), high[x] = std::max(high[x], p[x]);
            }
            hole.width_m = length(high - low);
            holes.push_back(std::move(hole));
        }
    }
    return holes;
}

std::vector<Triangle> fill_hole(const Surface& surface, const Hole& hole) {
    const auto n = hole.corners.size();
    if (n < 3 || n > kMostCorners) return {};
    std::set<Edge> taken;  // a patch must not use an edge of the skin twice
    const std::set<std::int32_t> rim(hole.corners.begin(), hole.corners.end());
    for (const auto& t : surface.triangles) {
        for (std::size_t c = 0; c < 3; ++c) {
            const auto a = t[c], b = t[(c + 1) % 3];
            if (rim.contains(a) && rim.contains(b)) taken.insert(std::minmax(a, b));
        }
    }
    const auto p = [&](std::size_t i) { return surface.points[static_cast<std::size_t>(hole.corners[i])]; };
    const auto free = [&](std::size_t i, std::size_t j) {
        const bool on_rim = j == i + 1 || (i == 0 && j == n - 1);
        return on_rim || !taken.contains(std::minmax(hole.corners[i], hole.corners[j]));
    };
    // The best way to close the corners from i to j is the best split at some k between them.
    constexpr double never = std::numeric_limits<double>::infinity();
    std::vector<std::vector<double>> area(n, std::vector<double>(n, 0.0));
    std::vector<std::vector<std::size_t>> split(n, std::vector<std::size_t>(n, 0));
    for (std::size_t span = 2; span < n; ++span) {
        for (std::size_t i = 0; i + span < n; ++i) {
            const std::size_t j = i + span;
            area[i][j] = never;
            if (!free(i, j)) continue;
            for (std::size_t k = i + 1; k < j; ++k) {
                const double sum = area[i][k] + area[k][j] + 0.5 * length(cross(p(k) - p(i), p(j) - p(i)));
                if (sum < area[i][j]) area[i][j] = sum, split[i][j] = k;
            }
        }
    }
    if (area[0][n - 1] == never) return {};
    std::vector<Triangle> patch;
    std::vector<std::pair<std::size_t, std::size_t>> open{{0, n - 1}};
    while (!open.empty()) {
        const auto [i, j] = open.back();
        open.pop_back();
        if (j < i + 2) continue;
        const auto k = split[i][j];
        patch.push_back({hole.corners[i], hole.corners[k], hole.corners[j]});
        open.emplace_back(i, k);
        open.emplace_back(k, j);
    }
    return patch;
}

}  // namespace matrix::geometry
