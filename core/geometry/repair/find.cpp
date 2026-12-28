#include "core/geometry/repair/find.hpp"

#include <algorithm>
#include <format>
#include <map>
#include <numeric>

namespace matrix::geometry {
namespace {

struct Edge {
    std::int32_t low, high;
    bool forward;
};

}  // namespace

std::vector<double> piece_sizes_m(const Surface& surface) {
    std::vector<std::int32_t> parent(surface.points.size());
    std::iota(parent.begin(), parent.end(), 0);
    const auto root = [&](std::int32_t i) {
        while (parent[static_cast<std::size_t>(i)] != i) {
            auto& up = parent[static_cast<std::size_t>(i)];
            up = parent[static_cast<std::size_t>(up)];
            i = up;
        }
        return static_cast<std::size_t>(i);
    };
    for (const auto& t : surface.triangles) {
        for (const auto corner : t) parent[root(corner)] = static_cast<std::int32_t>(root(t[0]));
    }
    std::map<std::size_t, std::pair<Point, Point>> boxes;  // the lowest and highest corner of each piece
    for (const auto& t : surface.triangles) {
        for (const auto corner : t) {
            const Point& p = surface.points[static_cast<std::size_t>(corner)];
            auto& [low, high] = boxes.try_emplace(root(corner), p, p).first->second;
            for (std::size_t x = 0; x < 3; ++x) {
                low[x] = std::min(low[x], p[x]);
                high[x] = std::max(high[x], p[x]);
            }
        }
    }
    std::vector<double> sizes;
    for (const auto& [first, box] : boxes) sizes.push_back(length(box.second - box.first));
    return sizes;
}

SurfaceReport find_problems(const Surface& surface) {
    SurfaceReport report;
    if (surface.triangles.empty()) return report;
    const auto at = [&](std::int32_t i) { return surface.points[static_cast<std::size_t>(i)]; };
    report.low = report.high = at(surface.triangles[0][0]);
    const Point origin = report.low;  // volumes are measured from a near point to lose fewer digits

    Point missing{};  // sum of all faces with their directions. Zero if nothing is missing
    std::vector<Edge> edges;
    edges.reserve(3 * surface.triangles.size());
    for (const auto& t : surface.triangles) {
        const Point a = at(t[0]) - origin, b = at(t[1]) - origin, c = at(t[2]) - origin;
        const Point face = 0.5 * cross(b - a, c - a);
        const double area = length(face);
        missing = missing + face;
        report.area_m2 += area;
        report.volume_m3 += dot(a, cross(b, c)) / 6.0;
        const double longest = std::max({length(b - a), length(c - b), length(a - c)});
        report.flat_triangles += area <= 1e-12 * longest * longest;
        // Two equal corners make a line. Its two sides run along one edge and would be counted as crowded.
        const bool is_line = t[0] == t[1] || t[1] == t[2] || t[2] == t[0];
        for (std::size_t c1 = 0; c1 < 3; ++c1) {
            const auto from = t[c1], to = t[(c1 + 1) % 3];
            if (!is_line) edges.push_back({std::min(from, to), std::max(from, to), from < to});
            for (std::size_t x = 0; x < 3; ++x) {
                report.low[x] = std::min(report.low[x], at(from)[x]);
                report.high[x] = std::max(report.high[x], at(from)[x]);
            }
        }
    }
    // By so much the volume changes if it is measured from another point of the box.
    if (report.volume_m3 != 0.0) {
        report.volume_doubt =
            length(missing) * length(report.high - report.low) / 6.0 / std::abs(report.volume_m3);
    }
    std::ranges::sort(edges, [](const Edge& a, const Edge& b) {
        return std::pair(a.low, a.high) < std::pair(b.low, b.high);
    });
    for (std::size_t i = 0; i < edges.size();) {
        std::size_t end = i;
        while (end < edges.size() && edges[end].low == edges[i].low && edges[end].high == edges[i].high)
            ++end;
        report.open_edges += end - i == 1;
        report.crowded_edges += end - i > 2;
        report.flipped_edges += end - i == 2 && edges[i].forward == edges[i + 1].forward;
        i = end;
    }
    report.pieces = piece_sizes_m(surface).size();
    return report;
}

std::vector<Problem> problems_of(const SurfaceReport& report) {
    std::vector<Problem> problems;
    const auto add = [&](std::size_t count, std::string_view what, std::string fix) {
        if (count > 0) problems.push_back({"E-SHAPE", std::format("{} {}", count, what), std::move(fix)});
    };
    add(report.open_edges, "open edges, so the skin has holes", "Repair it, which fills small holes");
    add(report.crowded_edges, "edges belong to more than two triangles", "Mesh it, which rebuilds the skin");
    add(report.flipped_edges, "edges join triangles that face opposite ways", "Repair it, which turns them");
    add(report.flat_triangles, "triangles have no area", "Repair it, or mesh it as it is");
    if (report.closed() && report.volume_m3 < 0.0) {
        problems.push_back({"E-SHAPE", "The skin is inside out", "Repair it, which turns it outwards"});
    }
    return problems;
}

}  // namespace matrix::geometry
