#include <algorithm>

#include "core/geometry/repair/find.hpp"
#include "tests/anatomy.hpp"

using namespace matrix;
using geometry::find_problems;

TEST_CASE("planted faults are counted", "[repair]") {
    const auto bone = tests::body_part("FJ3368");
    const auto good = find_problems(bone);
    REQUIRE(good.closed());
    REQUIRE(good.pieces == 1);
    REQUIRE(good.flat_triangles == 0);
    const auto middle = bone.triangles.size() / 2;
    auto faulty = bone;

    SECTION("a missing triangle leaves 3 open edges") {
        faulty.triangles.erase(faulty.triangles.begin() + static_cast<std::ptrdiff_t>(middle));
        const auto report = find_problems(faulty);
        CHECK(report.open_edges == 3);
        CHECK(report.flipped_edges == 0);
        CHECK(report.crowded_edges == 0);
        CHECK_FALSE(report.closed());
    }
    SECTION("a reversed triangle gives 3 flipped edges") {
        std::swap(faulty.triangles[middle][0], faulty.triangles[middle][1]);
        const auto report = find_problems(faulty);
        CHECK(report.flipped_edges == 3);
        CHECK(report.open_edges == 0);
        CHECK(report.crowded_edges == 0);
        CHECK_FALSE(report.closed());
    }
    SECTION("a double triangle gives 3 crowded edges") {
        faulty.triangles.push_back(faulty.triangles[middle]);
        const auto report = find_problems(faulty);
        CHECK(report.crowded_edges == 3);
        CHECK(report.open_edges == 0);
        CHECK_FALSE(report.closed());
    }
    SECTION("a triangle squeezed to a line is flat and leaves a hole") {
        faulty.triangles[middle][2] = faulty.triangles[middle][1];
        const auto report = find_problems(faulty);
        CHECK(report.flat_triangles == 1);
        CHECK(report.open_edges == 3);
        CHECK(report.crowded_edges == 0);
        CHECK(report.flipped_edges == 0);
    }
    SECTION("two merged points leave flat triangles but no hole") {
        const auto kept = faulty.triangles[middle][0], gone = faulty.triangles[middle][1];
        for (auto& t : faulty.triangles) std::ranges::replace(t, gone, kept);
        const auto report = find_problems(faulty);
        CHECK(report.flat_triangles == 2);  // on both sides of the edge between the two points
        CHECK(report.closed());
    }
    SECTION("a surface that is inside out has a negative volume") {
        for (auto& t : faulty.triangles) std::swap(t[0], t[1]);
        const auto report = find_problems(faulty);
        CHECK(report.closed());
        CHECK(std::abs(report.volume_m3 / good.volume_m3 + 1.0) < 1e-12);
    }
    SECTION("two bones are two pieces") {
        const auto other = tests::body_part("FJ3387");
        const auto shift = static_cast<std::int32_t>(faulty.points.size());
        faulty.points.insert(faulty.points.end(), other.points.begin(), other.points.end());
        for (const auto& t : other.triangles)
            faulty.triangles.push_back({t[0] + shift, t[1] + shift, t[2] + shift});
        CHECK(find_problems(faulty).pieces == 2);
        CHECK(find_problems(faulty).closed());
    }
}

TEST_CASE("an empty surface gives an empty report", "[repair]") {
    const auto report = find_problems({});
    CHECK(report.volume_m3 == 0.0);
    CHECK(report.pieces == 0);
}
