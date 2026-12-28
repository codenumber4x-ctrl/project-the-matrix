#include <algorithm>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <random>
#include <set>

#include "core/geometry/repair/fix.hpp"
#include "core/geometry/repair/holes.hpp"
#include "tests/anatomy.hpp"

using namespace matrix;
using geometry::find_problems;
using geometry::RepairOptions;
using geometry::Surface;
using geometry::Triangle;

namespace {

const geometry::Point& at(const Surface& s, std::int32_t i) { return s.points[static_cast<std::size_t>(i)]; }

/// Takes out the triangles that touch one point, which leaves a hole around it.
std::size_t cut_hole(Surface& s, std::int32_t point) {
    return std::erase_if(s.triangles, [&](const Triangle& t) { return std::ranges::count(t, point) > 0; });
}

std::size_t count_of(const geometry::RepairReport& report, std::string_view what) {
    std::size_t count = 0;
    for (const auto& step : report.steps) count += step.what.find(what) != std::string::npos ? step.count : 0;
    return count;
}

/// Each triangle by the places of its corners, starting with the lowest, so that its direction counts.
std::multiset<std::array<geometry::Point, 3>> places(const Surface& s) {
    std::multiset<std::array<geometry::Point, 3>> set;
    for (const auto& t : s.triangles) {
        std::array<geometry::Point, 3> corners{at(s, t[0]), at(s, t[1]), at(s, t[2])};
        std::ranges::rotate(corners, std::ranges::min_element(corners));
        set.insert(corners);
    }
    return set;
}

}  // namespace

TEST_CASE("a good bone is not changed by a repair", "[repair]") {
    const auto bone = tests::body_part("FJ3368");
    const auto repaired = geometry::repair_shape(bone, {});
    REQUIRE(repaired);
    CHECK(repaired.value().report.steps.empty());
    CHECK(repaired.value().report.left.empty());
    CHECK(repaired.value().report.change.largest_move_m < 1e-12);
    CHECK((places(repaired.value().surface) == places(bone)));
}

// Part of TST-GEO-105 and TST-GEO-106. Crossings, overlaps, and gaps are not looked for yet.
TEST_CASE("planted faults of a bone are put right one by one", "[TST-GEO-106][repair]") {
    const auto bone = tests::body_part("FJ3368");
    const auto good = find_problems(bone);
    const auto middle = bone.triangles.size() / 2;
    auto faulty = bone;

    SECTION("a turned patch and a double triangle") {
        for (std::size_t i = middle; i < middle + 20; ++i)
            std::swap(faulty.triangles[i][0], faulty.triangles[i][1]);
        faulty.triangles.push_back(faulty.triangles[3]);
        REQUIRE(find_problems(faulty).flipped_edges > 0);
        const auto repaired = geometry::repair_shape(faulty, {});
        REQUIRE(repaired);
        CHECK(count_of(repaired.value().report, "agree") == 20);
        CHECK(count_of(repaired.value().report, "double") == 1);
        CHECK((places(repaired.value().surface) == places(bone)));
        CHECK(repaired.value().report.change.largest_move_m < 1e-12);
    }
    SECTION("a bone that is inside out") {
        for (auto& t : faulty.triangles) std::swap(t[1], t[2]);
        const auto repaired = geometry::repair_shape(faulty, {});
        REQUIRE(repaired);
        CHECK(count_of(repaired.value().report, "outwards") == bone.triangles.size());
        CHECK((places(repaired.value().surface) == places(bone)));
    }
    SECTION("points that are split and moved a little are joined, and the movement is measured") {
        std::mt19937 random(6);
        std::uniform_real_distribution<double> small(-1e-6, 1e-6);
        Surface loose;
        double moved = 0.0;
        for (const auto& t : bone.triangles) {
            Triangle fresh{};
            for (std::size_t c = 0; c < 3; ++c) {
                const geometry::Point shift{{small(random), small(random), small(random)}};
                moved = std::max(moved, geometry::length(shift));
                fresh[c] = static_cast<std::int32_t>(loose.points.size());
                loose.points.push_back(at(bone, t[c]) + shift);
            }
            loose.triangles.push_back(fresh);
        }
        REQUIRE(find_problems(loose).open_edges == 3 * bone.triangles.size());
        const auto repaired = geometry::repair_shape(loose, {.join_m = 4e-6});
        REQUIRE(repaired);
        const auto& report = repaired.value().report;
        CHECK(report.after.closed());
        CHECK(repaired.value().surface.points.size() == bone.points.size());
        CHECK(report.change.largest_move_m > 0.0);
        CHECK(report.change.largest_move_m <= 2.0 * moved);
        CHECK(std::abs(report.after.volume_m3 / good.volume_m3 - 1.0) < 1e-3);
        // The same repair with a limit below its movement is refused.
        CHECK(geometry::repair_shape(loose, {.join_m = 4e-6, .max_move_m = 1e-7}).problem().code ==
              "E-SHAPE");
    }
    SECTION("a small hole is filled and a large one is left") {
        const auto point = bone.triangles[middle][0];
        const auto edges = cut_hole(faulty, point);
        REQUIRE(edges > 2);
        const auto holes = geometry::find_holes(faulty);
        REQUIRE(holes.size() == 1);
        CHECK(holes[0].corners.size() == edges);

        const auto repaired = geometry::repair_shape(faulty, {});
        REQUIRE(repaired);
        const auto& report = repaired.value().report;
        CHECK(count_of(report, "hole filled") == 1);
        CHECK(report.after.closed());
        CHECK(repaired.value().surface.triangles.size() ==
              bone.triangles.size() - 2);  // without the middle point
        CHECK(std::abs(report.after.volume_m3 / good.volume_m3 - 1.0) < 1e-3);
        CHECK(report.change.largest_move_m < 1e-12);

        const auto kept = geometry::repair_shape(faulty, {.largest_hole_m = 0.5 * holes[0].width_m});
        REQUIRE(kept);
        CHECK(kept.value().report.steps.empty());
        REQUIRE(kept.value().report.left.size() == 1);
        CHECK_THAT(kept.value().report.left[0].text, Catch::Matchers::ContainsSubstring("open edges"));
    }
    SECTION("two equal corners") {
        const auto kept = faulty.triangles[middle][0], gone = faulty.triangles[middle][1];
        for (auto& t : faulty.triangles) std::ranges::replace(t, gone, kept);
        const auto repaired = geometry::repair_shape(faulty, {});
        REQUIRE(repaired);
        CHECK(count_of(repaired.value().report, "without area") == 2);
        CHECK(repaired.value().report.after.closed());
        CHECK(repaired.value().report.after.flat_triangles == 0);
    }
}

TEST_CASE("specks in a real scan are removed, and the muscle stays", "[repair]") {
    // This file of the makers holds the muscle and two specks that no eye can see.
    const auto muscle = tests::body_part("FJ1478");
    const auto repaired = geometry::repair_shape(muscle, {});
    REQUIRE(repaired);
    const auto& report = repaired.value().report;
    CHECK(count_of(report, "loose pieces") == 2);
    CHECK(report.after.pieces == 1);
    CHECK(report.after.closed());
    CHECK(std::abs(report.after.volume_m3 / report.before.volume_m3 - 1.0) < 1e-6);
    CHECK(report.change.largest_move_m < 1e-12);
}

TEST_CASE("a hollow inside a bone stays a hollow", "[repair]") {
    // The bone once more, very small and turned inwards, stands for a hollow. It lies 6 mm below the skin, at
    // a place where the bone is thick enough.
    const auto bone = tests::body_part("FJ3387");
    const auto good = find_problems(bone);
    constexpr double scale = 0.005, deep_m = 6e-3, free_m = 4e-3;
    geometry::Point place{};
    for (std::size_t i = 0; place == geometry::Point{}; i += 7) {
        REQUIRE(i < bone.triangles.size());
        const auto& t = bone.triangles[i];
        const auto normal = geometry::cross(at(bone, t[1]) - at(bone, t[0]), at(bone, t[2]) - at(bone, t[0]));
        const auto p = at(bone, t[0]) - (deep_m / geometry::length(normal)) * normal;
        const bool free = std::ranges::all_of(bone.triangles, [&](const Triangle& other) {
            return geometry::distance(p, at(bone, other[0]), at(bone, other[1]), at(bone, other[2])) > free_m;
        });
        if (free) place = p;
    }
    auto both = bone;
    const auto shift = static_cast<std::int32_t>(bone.points.size());
    const auto middle = 0.5 * (good.low + good.high);
    for (const auto& p : bone.points) both.points.push_back(place + scale * (p - middle));
    for (const auto& t : bone.triangles) both.triangles.push_back({t[0] + shift, t[2] + shift, t[1] + shift});
    const auto repaired = geometry::repair_shape(both, {.smallest_piece_m = 1e-4});
    REQUIRE(repaired);
    CHECK(repaired.value().report.steps.empty());
    const double expected = good.volume_m3 * (1.0 - scale * scale * scale);
    CHECK(std::abs(repaired.value().report.after.volume_m3 / expected - 1.0) < 1e-9);
}

TEST_CASE("shapes without anything in them are refused", "[repair]") {
    CHECK(geometry::repair_shape({}, {}).problem().code == "E-SHAPE");
    auto bone = tests::body_part("FJ3387");
    CHECK(geometry::repair_shape(bone, {.join_m = -1.0}).problem().code == "E-INPUT");
    for (auto& p : bone.points) p = bone.points[0];
    CHECK(geometry::repair_shape(bone, {}).problem().code == "E-SHAPE");
}
