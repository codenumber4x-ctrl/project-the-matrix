#include "core/geometry/single_file.hpp"

#include <algorithm>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "core/files/scratch.hpp"
#include "tests/mesh_of.hpp"

using namespace matrix;
using geometry::Mesh;
using geometry::MeshOptions;
using geometry::Surface;

TEST_CASE("specks in a scan are found by their size", "[repair][single-file]") {
    // This file of the makers holds the muscle and two specks that no eye can see.
    auto sizes_m = geometry::piece_sizes_m(tests::body_part("FJ1478"));
    std::ranges::sort(sizes_m);
    REQUIRE(sizes_m.size() == 3);
    CHECK(sizes_m[0] < 1e-5);
    CHECK(sizes_m[1] < 4e-4);
    CHECK(sizes_m[2] > 0.3);
}

TEST_CASE("a mesh that fell into pieces is made again, up to three times", "[ftetwild][single-file]") {
    // The muscle comes with two specks of its own, which must not excuse a loose element.
    const auto* part = GENERATE("FJ3365", "FJ1478");
    CAPTURE(part);
    const auto source = tests::body_part_file(part);
    const auto millimetres = units::parse_unit("mm");
    REQUIRE(millimetres);
    auto whole = tests::mesh_of(tests::body_part(part), 20.0, 1.0);
    while (geometry::piece_sizes_m(geometry::surface_of(whole)).size() > 1) {
        whole = tests::mesh_of(tests::body_part(part), 20.0, 1.0);  // the fault itself, which is rare
    }
    // The first element once more, with corners of its own.
    auto broken = whole;
    geometry::Tet loose{};
    for (std::size_t i = 0; i < 4; ++i) {
        loose[i] = static_cast<std::int32_t>(broken.points.size());
        broken.points.push_back(broken.points[static_cast<std::size_t>(broken.tets[0][i])]);
    }
    broken.tets.push_back(loose);

    const files::ScratchFolder folder;
    const auto target = folder.path() / "part.msh";
    int calls = 0;
    SECTION("the second mesh is good") {
        const auto made = geometry::mesh_file(source, target, millimetres.value(), {},
                                              [&](const Surface&, const MeshOptions&) -> Outcome<Mesh> {
                                                  return ++calls == 1 ? broken : whole;
                                              });
        REQUIRE(made);
        CHECK(made.value().tries == 2);
        CHECK(made.value().mesh.tets == whole.tets);
        const auto again = geometry::read_mesh(target, std::nullopt);
        REQUIRE(again);
        CHECK(again.value().tets == whole.tets);
        CHECK(again.value().points == whole.points);
    }
    SECTION("no mesh is good") {
        const auto made = geometry::mesh_file(source, target, millimetres.value(), {},
                                              [&](const Surface&, const MeshOptions&) -> Outcome<Mesh> {
                                                  ++calls;
                                                  return broken;
                                              });
        REQUIRE_FALSE(made);
        CHECK(made.problem().code == "E-MESH");
        CHECK(calls == 3);
        CHECK_FALSE(std::filesystem::exists(target));
    }
}

TEST_CASE("a mesh that is another body than the shape is refused, and nothing is written",
          "[mesh][single-file]") {
    const auto femur = tests::body_part("FJ3365");
    const auto good = tests::mesh_of(femur, 20.0, 2.0);
    const files::ScratchFolder folder;
    const auto target = folder.path() / "part.msh";
    const auto mesh_with = [&](auto change) {
        return geometry::mesh_file(tests::body_part_file("FJ3365"), target, units::parse_unit("mm").value(),
                                   {.max_change_m = 2e-3},
                                   [&](const Surface&, const MeshOptions&) -> Outcome<Mesh> {
                                       auto mesh = good;
                                       for (auto& point : mesh.points) change(point);
                                       return mesh;
                                   });
    };
    const auto refused_for = [&](const std::string& reason, auto change) {
        const auto made = mesh_with(change);
        REQUIRE_FALSE(made);
        CHECK(made.problem().code == "E-MESH");
        CHECK_THAT(made.problem().text, Catch::Matchers::ContainsSubstring(reason));
        CHECK_FALSE(made.problem().fix.empty());
        CHECK_FALSE(std::filesystem::exists(target));
    };
    refused_for("less volume", [](auto& point) { point[0] *= 0.9; });
    refused_for("more volume", [](auto& point) { point[0] *= 1.2; });
    refused_for("allowed 2 mm", [](auto& point) { point[0] += 0.04; });
    CHECK(mesh_with([](auto& point) { point[0] += 0.015; }));
}

TEST_CASE("the limits for a mesh are 5 % of the volume, and ten times the allowed distance", "[mesh]") {
    CHECK_FALSE(geometry::find_strays({.largest_move_m = 0.0099, .volume_change = -0.049}, 1e-3));
    CHECK(geometry::find_strays({.largest_move_m = 0.0, .volume_change = -0.051}, 1e-3));
    CHECK(geometry::find_strays({.largest_move_m = 0.0, .volume_change = 0.051}, 1e-3));
    CHECK(geometry::find_strays({.largest_move_m = 0.0101, .volume_change = 0.0}, 1e-3));
    // A thin tip shorter than one element may be lost.
    CHECK_FALSE(geometry::find_strays({.largest_move_m = 0.0149, .volume_change = 0.0}, 1e-3, 0.0, 0.015));
    CHECK(geometry::find_strays({.largest_move_m = 0.0151, .volume_change = 0.0}, 1e-3, 0.0, 0.015));
    // The volume of a shape with holes is in doubt.
    CHECK_FALSE(geometry::find_strays({.largest_move_m = 0.0, .volume_change = 0.5}, 1e-3, 0.46));
    CHECK(geometry::find_strays({.largest_move_m = 0.0101, .volume_change = 0.0}, 1e-3, 0.46));
}
