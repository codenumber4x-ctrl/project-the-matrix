#include <algorithm>
#include <limits>

#include "core/geometry/repair/measure.hpp"
#include "tests/anatomy.hpp"

using namespace matrix;
using geometry::dot;
using geometry::Point;
using geometry::Surface;

namespace {

Surface moved(Surface surface, const Point& by) {
    for (auto& p : surface.points) p = p + by;
    return surface;
}

/// Distance to a triangle by the regions of its plane (Ericson 2004), not by its edges as in our code.
double distance_by_regions(const Point& p, const Point& a, const Point& b, const Point& c) {
    const Point ab = b - a, ac = c - a, ap = p - a, bp = p - b, cp = p - c;
    const double d1 = dot(ab, ap), d2 = dot(ac, ap), d3 = dot(ab, bp), d4 = dot(ac, bp), d5 = dot(ab, cp),
                 d6 = dot(ac, cp);
    if (d1 <= 0 && d2 <= 0) return geometry::length(ap);
    if (d3 >= 0 && d4 <= d3) return geometry::length(bp);
    if (d6 >= 0 && d5 <= d6) return geometry::length(cp);
    const double vc = d1 * d4 - d3 * d2, vb = d5 * d2 - d1 * d6, va = d3 * d6 - d5 * d4;
    if (vc <= 0 && d1 >= 0 && d3 <= 0) return geometry::length(ap - (d1 / (d1 - d3)) * ab);
    if (vb <= 0 && d2 >= 0 && d6 <= 0) return geometry::length(ap - (d2 / (d2 - d6)) * ac);
    if (va <= 0 && d4 >= d3 && d5 >= d6) {
        return geometry::length(bp - ((d4 - d3) / ((d4 - d3) + (d5 - d6))) * (c - b));
    }
    const double sum = va + vb + vc;
    return geometry::length(ap - (vb / sum) * ab - (vc / sum) * ac);
}

/// Every corner against every triangle. The surfaces used here have no unused points.
double one_way_plain(const Surface& from, const Surface& to) {
    double largest = 0.0;
    for (const auto& p : from.points) {
        double nearest = std::numeric_limits<double>::infinity();
        for (const auto& t : to.triangles) {
            nearest = std::min(nearest, distance_by_regions(p, to.points[static_cast<std::size_t>(t[0])],
                                                            to.points[static_cast<std::size_t>(t[1])],
                                                            to.points[static_cast<std::size_t>(t[2])]));
        }
        largest = std::max(largest, nearest);
    }
    return largest;
}

double plain(const Surface& a, const Surface& b) {
    return std::max(one_way_plain(a, b), one_way_plain(b, a));
}

}  // namespace

TEST_CASE("an unchanged shape has moved by nothing", "[repair]") {
    const auto bone = tests::body_part("FJ3368");
    const auto change = geometry::measure_change(bone, bone);
    CHECK(change.largest_move_m < 1e-15);  // rounding only
    CHECK(change.volume_change == 0.0);
}

TEST_CASE("a bone moved by 1 mm has moved by 1 mm", "[repair]") {
    const auto bone = tests::body_part("FJ3368");
    for (const Point& by : {Point{1e-3, 0, 0}, Point{0, 0, -1e-3}, Point{0.6e-3, 0.0, 0.8e-3}}) {
        const auto change = geometry::measure_change(bone, moved(bone, by));
        // Never more, and the point that was foremost is now exactly 1 mm in front of the old shape.
        CHECK(std::abs(change.largest_move_m - 1e-3) < 1e-12);
        CHECK(std::abs(change.volume_change) < 1e-9);
    }
}

TEST_CASE("the fast search finds the same distance as trying every pair", "[repair]") {
    const auto muscle = tests::body_part("FJ1480");
    auto larger = muscle;
    for (auto& p : larger.points) p = 1.02 * (p - muscle.points[0]) + muscle.points[0];
    auto dented = muscle;
    dented.points[17] = dented.points[17] + Point{3e-3, -2e-3, 1e-3};
    for (const auto& other :
         {moved(muscle, {2e-3, 1e-3, -4e-3}), larger, dented, tests::body_part("FJ1517")}) {
        const double expected = plain(muscle, other);
        CHECK(std::abs(geometry::measure_change(muscle, other).largest_move_m - expected) < 1e-12);
    }
    CHECK(std::abs(geometry::measure_change(muscle, larger).volume_change - (1.02 * 1.02 * 1.02 - 1.0)) <
          1e-9);
}

TEST_CASE("a shape that is inside out is compared by the size of its volume", "[repair]") {
    const auto bone = tests::body_part("FJ3387");
    auto inside_out = bone;
    for (auto& t : inside_out.triangles) std::swap(t[0], t[1]);
    CHECK(std::abs(geometry::measure_change(inside_out, bone).volume_change) < 1e-9);
    CHECK(std::abs(geometry::measure_change(bone, inside_out).volume_change + 2.0) <
          1e-9);  // a new fault shows
}

TEST_CASE("nothing to compare is never called unchanged", "[repair]") {
    const auto bone = tests::body_part("FJ3387");
    CHECK(geometry::measure_change(bone, {}).largest_move_m == std::numeric_limits<double>::infinity());
    CHECK(geometry::measure_change({}, bone).largest_move_m == std::numeric_limits<double>::infinity());
}
