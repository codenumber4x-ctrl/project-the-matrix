#include "core/geometry/mesh/select.hpp"

#include <algorithm>

#include "tests/anatomy.hpp"

using namespace matrix;
using geometry::Point;

TEST_CASE("the long axis of a bone runs along its two farthest points", "[select]") {
    const auto points = tests::body_part("FJ3368").points;
    const auto axis = geometry::long_axis(points);
    CHECK(std::abs(geometry::length(axis) - 1.0) < 1e-12);
    CHECK(axis[2] > 0.0);  // the scan stands upright, so height is its largest part
    CHECK(axis[2] > std::max(std::abs(axis[0]), std::abs(axis[1])));

    Point farthest{};
    for (std::size_t i = 0; i < points.size(); ++i) {
        for (std::size_t j = 0; j < i; ++j) {
            const Point apart = points[i] - points[j];
            if (geometry::dot(apart, apart) > geometry::dot(farthest, farthest)) farthest = apart;
        }
    }
    // Both ends of a bone are wide, so the two directions differ by a few degrees.
    CHECK(std::abs(geometry::dot(axis, farthest)) / geometry::length(farthest) > std::cos(0.15));

    auto upside_down = points;
    for (auto& p : upside_down) p = -1.0 * p;
    CHECK(geometry::length(geometry::long_axis(upside_down) - axis) < 1e-9);
}

TEST_CASE("points are chosen by their share of the length", "[select]") {
    const auto points = tests::body_part("FJ1478").points;
    const auto axis = geometry::long_axis(points);
    CHECK(geometry::select_along(points, axis, 0.0, 1.0).size() == points.size());
    CHECK(geometry::select_along(points, axis, 0.6, 0.4).empty());

    double low = 1e9, high = -1e9;
    for (const auto& p : points) {
        low = std::min(low, geometry::dot(p, axis));
        high = std::max(high, geometry::dot(p, axis));
    }
    const auto start = geometry::select_along(points, axis, 0.0, 0.1);
    REQUIRE_FALSE(start.empty());
    std::size_t expected = 0;
    for (const auto& p : points) expected += geometry::dot(p, axis) <= low + 0.1 * (high - low);
    CHECK(start.size() == expected);
    for (const auto i : start) {
        CHECK(geometry::dot(points[static_cast<std::size_t>(i)], axis) <= low + 0.1 * (high - low) + 1e-12);
    }
    const auto end = geometry::select_along(points, axis, 0.9, 1.0);
    REQUIRE_FALSE(end.empty());
    std::vector<std::int32_t> both;
    std::ranges::set_intersection(start, end, std::back_inserter(both));
    CHECK(both.empty());
}
