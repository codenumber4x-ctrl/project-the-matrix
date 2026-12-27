#pragma once

#include <array>
#include <cmath>
#include <cstdint>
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

/// A skin of triangles. Seen from outside, each triangle runs counter-clockwise.
struct Surface {
    std::vector<Point> points;
    std::vector<Triangle> triangles;
};

/// A solid cut into four-sided elements. Points 1, 2, 3 run counter-clockwise seen from point 4.
struct Mesh {
    std::vector<Point> points;
    std::vector<Tet> tets;
};

}  // namespace matrix::geometry
