#include <algorithm>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <random>

#include "adapters/commands/file_commands.hpp"
#include "core/files/scratch.hpp"
#include "core/geometry/single_file.hpp"
#include "tests/anatomy.hpp"

using namespace matrix;
using Catch::Matchers::ContainsSubstring;

namespace {

units::Unit unit(std::string_view name) { return units::parse_unit(name).value(); }

}  // namespace

// Part of TST-GEO-101 and TST-OPEN-103. Its named faces need a CAD part, and we make no models of our own.
TEST_CASE("a bone is the same after a CAD file", "[TST-GEO-101][opencascade]") {
    commands::add_file_tools();
    const auto bone = tests::body_part("FJ3387");
    const auto before = geometry::find_problems(bone);
    REQUIRE(before.closed());
    const files::ScratchFolder folder;
    const std::string ending = GENERATE(".step", ".stp", ".brep", ".iges");
    CAPTURE(ending);
    const auto path = folder.path() / ("tibia" + ending);
    const auto report = geometry::export_shape(bone, path, {});
    if (!report) FAIL(report.problem().text);
    REQUIRE(report.value().lost.size() == 1);
    CHECK_THAT(report.value().lost[0].text, ContainsSubstring("flat face"));

    const bool brep = ending == ".brep";
    if (brep) CHECK(geometry::import_file(path, {}).problem().code == "E-UNIT");
    if (!brep) CHECK(geometry::import_file(path, {.unit = unit("mm")}).problem().code == "E-UNIT");
    const auto read = geometry::import_file(path, {.unit = brep ? std::optional(unit("mm")) : std::nullopt});
    if (!read) FAIL(read.problem().text);
    CHECK(read.value().warnings.empty());
    const auto skin = geometry::joined(read.value());
    const auto after = geometry::find_problems(skin);
    CHECK(skin.triangles.size() == bone.triangles.size());
    CHECK(after.closed());
    CHECK(std::abs(after.volume_m3 / before.volume_m3 - 1.0) < 1e-9);
    CHECK(std::abs(after.area_m2 / before.area_m2 - 1.0) < 1e-9);
    CHECK(geometry::length(after.low - before.low) < 1e-9);
    CHECK(geometry::length(after.high - before.high) < 1e-9);
    if (ending == ".step") {
        CHECK(read.value().unit == "millimetre");
        CHECK_THAT(read.value().parts.at(0).name, ContainsSubstring("tibia"));
    }
}

TEST_CASE("damaged CAD files never end the program", "[opencascade]") {
    commands::add_file_tools();
    const files::ScratchFolder folder;
    const std::string ending = GENERATE(".step", ".brep", ".iges");
    CAPTURE(ending);
    const auto path = folder.path() / ("tibia" + ending);
    REQUIRE(geometry::export_shape(tests::body_part("FJ3387"), path, {}));
    const auto data = files::read_all(path).value();
    const auto mm = ending == ".brep" ? std::optional(unit("mm")) : std::nullopt;
    std::mt19937 random(9);
    std::size_t refused = 0;
    for (int i = 0; i < 12; ++i) {
        auto broken = data.substr(0, i % 2 == 0 ? random() % data.size() : data.size());
        for (int n = 0; i % 2 == 1 && n < 200; ++n)
            broken[random() % broken.size()] = static_cast<char>(random() % 256);
        REQUIRE(files::write_safely(path, broken));
        const auto read = geometry::import_file(path, {.unit = mm});
        if (!read) CHECK_FALSE(read.problem().fix.empty());
        refused += !read;
    }
    CHECK(refused > 0);
    REQUIRE(files::write_safely(path, "no shape"));
    const auto none = geometry::import_file(path, {.unit = mm});
    REQUIRE_FALSE(none);
    CHECK((none.problem().code == "E-READ" || none.problem().code == "E-WORKER"));
    CHECK(geometry::import_file(folder.path() / "missing.step", {}).problem().code == "E-READ");
}

TEST_CASE("shapes that CAD files cannot hold are refused", "[opencascade]") {
    commands::add_file_tools();
    const files::ScratchFolder folder;
    auto bone = tests::body_part("FJ3387");
    bone.triangles[5][1] = bone.triangles[5][0];
    CHECK(geometry::export_shape(bone, folder.path() / "a.step", {}).problem().code == "E-SHAPE");
    CHECK(std::filesystem::is_empty(folder.path()));
    const auto large = tests::body_part("FJ2810");  // 203,382 triangles
    CHECK(geometry::export_shape(large, folder.path() / "a.step", {}).problem().code == "E-EXPORT");
}
