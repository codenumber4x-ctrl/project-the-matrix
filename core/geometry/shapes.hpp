#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace matrix::geometry {

/// A place or direction, in metres unless its name says otherwise.
struct Point : std::array<double, 3> {};
using Triangle = std::array<std::int32_t, 3>;
using Tet = std::array<std::int32_t, 4>;

inline Point operator-(const Point& a, const Point& b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }
inline Point operator+(const Point& a, const Point& b) { return {a[0] + b[0], a[1] + b[1], a[2] + b[2]}; }
inline Point operator*(double s, const Point& a) { return {s * a[0], s * a[1], s * a[2]}; }
inline double dot(const Point& a, const Point& b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
inline double length(const Point& a) { return std::sqrt(dot(a, a)); }
inline Point cross(const Point& a, const Point& b) {
    return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
}

/// Of the box around the points, whose sides follow x, y, and z.
inline double longest_side(const std::vector<Point>& points) {
    double longest = 0.0;
    for (std::size_t axis = 0; axis < 3 && !points.empty(); ++axis) {
        const auto [low, high] =
            std::ranges::minmax(points, {}, [axis](const Point& point) { return point[axis]; });
        longest = std::max(longest, high[axis] - low[axis]);
    }
    return longest;
}

/// A skin of triangles. Seen from outside, each triangle runs counter-clockwise.
struct Surface {
    std::vector<Point> points;
    std::vector<Triangle> triangles;
};

/// A named group of a mesh. Loads and materials refer to its name, so they survive a new file.
struct Region {
    std::string name;
    std::vector<std::int32_t> tets;    ///< numbers of elements, from 0
    std::vector<Triangle> faces;       ///< by their points
    std::vector<std::int32_t> points;  ///< numbers of points, from 0
    bool operator==(const Region&) const = default;
};

/// A solid cut into four-sided elements. Points 1, 2, 3 run counter-clockwise seen from point 4.
struct Mesh {
    std::vector<Point> points;
    std::vector<Tet> tets;
    std::vector<Region> regions{};
    /// Empty, or for each element a point in the middle of its edges 1-2, 2-3, 3-1, 1-4, 2-4, and 3-4. This
    /// is also the order of FEBio and VTK. Gmsh swaps the last two.
    std::vector<std::array<std::int32_t, 6>> middles{};
};

/// Corners, from 0, at the ends of the edges that `middles` follows.
inline constexpr std::array<std::array<std::size_t, 2>, 6> tet_edges{
    {{0, 1}, {1, 2}, {2, 0}, {0, 3}, {1, 3}, {2, 3}}};

}  // namespace matrix::geometry
