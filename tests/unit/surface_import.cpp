#include <algorithm>
#include <catch2/generators/catch_generators.hpp>
#include <cstring>
#include <format>

#include "core/files/scratch.hpp"
#include "core/geometry/repair/find.hpp"
#include "tests/anatomy.hpp"

using namespace matrix;
using geometry::Surface;

namespace {

units::Unit unit(std::string_view name) { return units::parse_unit(name).value(); }

std::string as_text_stl(const Surface& surface) {
    std::string text = "solid bone\n";
    for (const auto& t : surface.triangles) {
        text += "facet normal 0 0 0\n outer loop\n";
        for (const auto corner : t) {
            const auto& p = surface.points[static_cast<std::size_t>(corner)];
            text += std::format("  vertex {} {} {}\n", p[0], p[1], p[2]);
        }
        text += " endloop\nendfacet\n";
    }
    return text + "endsolid bone\n";
}

/// Largest difference between two boxes, in metres.
double box_difference(const geometry::SurfaceReport& a, const geometry::SurfaceReport& b) {
    double largest = 0.0;
    for (std::size_t x = 0; x < 3; ++x) {
        largest = std::max({largest, std::abs(a.low[x] - b.low[x]), std::abs(a.high[x] - b.high[x])});
    }
    return largest;
}

}  // namespace

TEST_CASE("TST-GEO-102 closed surface with units asked", "[TST-GEO-102]") {
    const std::string id = GENERATE("FJ3365", "FJ3368", "FJ3387");  // right femur, humerus, tibia
    const auto facts = tests::stated_by_makers(id);
    INFO(facts.name);
    const files::ScratchFolder folder;
    const auto stl = folder.path() / "bone.stl";
    REQUIRE(geometry::write_surface(stl, tests::body_part(id)).ok());

    for (const auto& path : {stl, tests::body_part_file(id)}) {
        const auto asked = geometry::read_surface(path, std::nullopt);
        REQUIRE_FALSE(asked.ok());
        CHECK(asked.problem().code == "E-UNIT");
        CHECK(geometry::read_surface(path, unit("kPa")).problem().code == "E-UNIT");
    }

    const auto bone = geometry::read_surface(stl, unit("m"));
    REQUIRE(bone.ok());
    const auto report = geometry::find_problems(bone.value());
    CHECK(report.closed());
    for (std::size_t x = 0; x < 3; ++x) {
        // The file holds single precision: near 1.3 m that is steps of 0.12 micrometres.
        CHECK(std::abs(report.low[x] * 1e3 - facts.low_mm[x]) < 1e-3);
        CHECK(std::abs(report.high[x] * 1e3 - facts.high_mm[x]) < 1e-3);
    }
}

TEST_CASE("one bone is the same as OBJ and as binary and text STL", "[import]") {
    const auto obj = tests::body_part("FJ3368");
    const auto facts = geometry::find_problems(obj);
    const files::ScratchFolder folder;
    REQUIRE(geometry::write_surface(folder.path() / "binary.stl", obj).ok());
    REQUIRE(files::write_safely(folder.path() / "text.STL", as_text_stl(obj)).ok());

    const auto text = geometry::read_surface(folder.path() / "text.STL", unit("m"));
    REQUIRE(text.ok());
    CHECK(text.value().points.size() == obj.points.size());
    CHECK(box_difference(geometry::find_problems(text.value()), facts) == 0.0);  // all digits were written
    CHECK(std::abs(geometry::find_problems(text.value()).volume_m3 / facts.volume_m3 - 1.0) < 1e-12);

    const auto binary = geometry::read_surface(folder.path() / "binary.stl", unit("m"));
    REQUIRE(binary.ok());
    const auto report = geometry::find_problems(binary.value());
    CHECK(binary.value().triangles.size() == obj.triangles.size());
    CHECK(binary.value().points.size() == obj.points.size());
    CHECK(report.closed());
    CHECK(box_difference(report, facts) < 1e-7);
    CHECK(std::abs(report.volume_m3 / facts.volume_m3 - 1.0) < 1e-5);

    const auto small = geometry::read_surface(folder.path() / "binary.stl", unit("mm"));
    REQUIRE(small.ok());
    CHECK(std::abs(geometry::find_problems(small.value()).volume_m3 * 1e9 / report.volume_m3 - 1.0) < 1e-9);
}

TEST_CASE("a binary STL whose text starts with solid is still read as binary", "[import]") {
    const files::ScratchFolder folder;
    const auto path = folder.path() / "bone.stl";
    const auto bone = tests::body_part("FJ3387");
    REQUIRE(geometry::write_surface(path, bone).ok());
    auto data = files::read_all(path).value();
    data.replace(0, 10, "solid bone");
    REQUIRE(files::write_safely(path, data).ok());
    const auto again = geometry::read_surface(path, unit("m"));
    REQUIRE(again.ok());
    CHECK(again.value().triangles.size() == bone.triangles.size());
}
