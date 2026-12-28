#include <algorithm>
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <numbers>

#include "core/geometry/selection/rules.hpp"

using namespace matrix;
using namespace matrix::geometry;
using Catch::Approx;

namespace {

/// The unit cube of n by n by n cells, each cut into six elements that fit together.
Mesh cube(int n, double shift = 0.0) {
    Mesh mesh;
    const auto number = [n](int x, int y, int z) { return x + (n + 1) * (y + (n + 1) * z); };
    for (int z = 0; z <= n; ++z) {
        for (int y = 0; y <= n; ++y) {
            for (int x = 0; x <= n; ++x)
                mesh.points.push_back({1.0 * x / n + shift, 1.0 * y / n, 1.0 * z / n});
        }
    }
    constexpr std::array<std::array<int, 3>, 6> orders{
        {{0, 1, 2}, {1, 2, 0}, {2, 0, 1}, {1, 0, 2}, {0, 2, 1}, {2, 1, 0}}};
    for (int cell = 0; cell < n * n * n; ++cell) {
        for (std::size_t o = 0; o < orders.size(); ++o) {
            std::array<int, 3> at{cell % n, cell / n % n, cell / n / n};
            Tet tet{number(at[0], at[1], at[2])};
            for (std::size_t step = 0; step < 3; ++step) {
                ++at[static_cast<std::size_t>(orders[o][step])];
                tet[step + 1] = number(at[0], at[1], at[2]);
            }
            if (o >= 3) std::swap(tet[1], tet[2]);
            mesh.tets.push_back(tet);
        }
    }
    return mesh;
}

SelectRule rule(const Json& fields) {
    auto read = read_rule(fields);
    if (!read) FAIL(read.problem().text);
    return read.value();
}

const Json kTop{{"by", "side"}, {"direction", {0, 0, 2}}, {"angle_rad", 0.2}};

}  // namespace

TEST_CASE("Rules find sides, planes, boxes, balls, and slices") {
    const auto shape = Selectable::from(cube(4));
    const auto faces = [&](const Json& fields) {
        return select_by_rule(shape, RegionKind::kFaces, {rule(fields)});
    };
    CHECK(area_of(shape, faces({{"by", "all"}})) == Approx(6.0));
    CHECK(area_of(shape, faces(kTop)) == Approx(1.0));
    CHECK(faces(kTop) ==
          faces({{"by", "plane"}, {"place", {0, 0, 1}}, {"direction", {0, 0, 1}}, {"distance_m", 1e-6}}));
    CHECK(area_of(shape, faces({{"by", "box"}, {"low", {0, 0, 0.99}}, {"high", {0.5, 1, 1}}})) ==
          Approx(0.5));
    const Json slice{{"by", "along"}, {"direction", {0, 0, 1}}, {"low_m", -1}, {"high_m", 0.25}};
    CHECK(area_of(shape, faces(slice)) == Approx(2.0));
    CHECK(select_by_rule(shape, RegionKind::kVolume, {rule(slice)}).size() == 4 * 4 * 6);
    CHECK(select_by_rule(shape, RegionKind::kPoints, {rule(slice)}).size() == 2 * 25);
    const Json ball{{"by", "ball"}, {"place", {0, 0, 0}}, {"distance_m", 0.26}};
    CHECK(select_by_rule(shape, RegionKind::kPoints, {rule(ball)}).size() == 4);
}

TEST_CASE("A picked face grows up to a sharp edge, and a rule can take away") {
    const auto shape = Selectable::from(cube(4));
    const Json picked{{"by", "grow"}, {"place", {0.4, 0.6, 1.001}}, {"angle_rad", 0.5}};
    const auto top = select_by_rule(shape, RegionKind::kFaces, {rule(picked)});
    CHECK(top == select_by_rule(shape, RegionKind::kFaces, {rule(kTop)}));
    const Json near_top{{"by", "patch"}, {"place", {0.4, 0.6, 1.001}}, {"angle_rad", 1.0}};
    CHECK(select_by_rule(shape, RegionKind::kFaces, {rule(near_top)}) == top);
    auto minus = rule({{"by", "place"}, {"place", {0.4, 0.6, 1.0}}});
    minus.take_away = true;
    CHECK(select_by_rule(shape, RegionKind::kFaces, {rule(picked), minus}).size() == top.size() - 1);
    const Json everywhere{{"by", "grow"}, {"place", {0, 0, 1}}, {"angle_rad", std::numbers::pi}};
    CHECK(select_by_rule(shape, RegionKind::kFaces, {rule(everywhere)}).size() == shape.skin.size());
}

TEST_CASE("A region is found again on another mesh, and what is lost is told") {
    const auto old = Selectable::from(cube(4));
    for (const auto kind : {RegionKind::kFaces, RegionKind::kPoints}) {
        const auto patch = patch_of(old, kind, select_by_rule(old, kind, {rule(kTop)}));
        const auto same = match_region(patch, old);
        CHECK(same.chosen == select_by_rule(old, kind, {rule(kTop)}));
        CHECK(same.share == 1.0);
        CHECK(same.lost.empty());
        const auto far = match_region(patch, Selectable::from(cube(4, 5.0)));
        CHECK(far.chosen.empty());
        CHECK(far.share == 0.0);
        CHECK_FALSE(far.lost.empty());
    }
    const auto faces =
        patch_of(old, RegionKind::kFaces, select_by_rule(old, RegionKind::kFaces, {rule(kTop)}));
    for (const int n : {2, 3, 7}) {
        const auto finer = Selectable::from(cube(n));
        const auto found = match_region(faces, finer);
        CHECK(found.chosen == select_by_rule(finer, RegionKind::kFaces, {rule(kTop)}));
        CHECK(found.share == Approx(1.0));
    }
    const auto half = match_region(faces, Selectable::from(cube(4, 0.5)));
    CHECK(half.share > 0.4);
    CHECK(half.share < 0.8);
    CHECK_FALSE(half.lost.empty());
}

TEST_CASE("Wrong rules are refused with a reason") {
    CHECK(read_rule({{"by", "sidee"}}).problem().text.find("side") != std::string::npos);
    CHECK_FALSE(read_rule({{"by", "ball"}, {"place", {1, 2}}, {"distance_m", 1}}).ok());
    CHECK_FALSE(read_rule({{"by", "ball"}, {"place", {1, 2, 3}}}).ok());
    CHECK_FALSE(read_rule({{"by", "side"}, {"direction", {0, 0, 0}}, {"angle_rad", 1}}).ok());
    CHECK_FALSE(read_rule("top").ok());
    const auto read = rule(kTop);
    CHECK(as_json(rule(as_json(read))) == as_json(read));
}
