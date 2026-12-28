#include <algorithm>
#include <catch2/generators/catch_generators.hpp>
#include <cstring>
#include <format>
#include <random>

#include "core/files/scratch.hpp"
#include "core/geometry/export/export.hpp"
#include "core/geometry/import/import.hpp"
#include "core/geometry/repair/find.hpp"
#include "tests/anatomy.hpp"

using namespace matrix;
using geometry::Surface;

namespace {

units::Unit unit(std::string_view name) { return units::parse_unit(name).value(); }

/// Largest distance between corners of the same triangles.
double farthest(const Surface& a, const Surface& b) {
    REQUIRE(a.triangles.size() == b.triangles.size());
    double largest = 0.0;
    for (std::size_t i = 0; i < a.triangles.size(); ++i) {
        for (std::size_t c = 0; c < 3; ++c) {
            const auto& p = a.points[static_cast<std::size_t>(a.triangles[i][c])];
            const auto& q = b.points[static_cast<std::size_t>(b.triangles[i][c])];
            largest = std::max(largest, geometry::length(p - q));
        }
    }
    return largest;
}

std::string as_ply(const Surface& s, bool text) {
    std::string data = std::format(
        "ply\nformat {} 1.0\ncomment a bone\nelement vertex {}\nproperty float quality\nproperty double x\n"
        "property double y\nproperty double z\nelement face {}\nproperty uchar red\n"
        "property list uchar int vertex_index\nelement edge 1\nproperty int vertex1\nend_header\n",
        text ? "ascii" : "binary_big_endian", s.points.size(), s.triangles.size());
    const auto add = [&]<class T>(T value) {
        if (text) {
            data += std::format("{} ", value);
            return;
        }
        std::array<char, sizeof(T)> bytes{};
        std::memcpy(bytes.data(), &value, sizeof(T));
        data.append(bytes.rbegin(), bytes.rend());
    };
    const auto count = [&](unsigned char value) { text ? add(int{value}) : add(value); };
    for (const auto& p : s.points) {
        add(1.0F);
        for (const double x : p) add(x);
    }
    for (const auto& t : s.triangles) {
        count(200);
        count(3);
        for (const auto corner : t) add(corner);
    }
    add(std::int32_t{7});
    return data;
}

}  // namespace

// Part of TST-OPEN-103: each format, read back by our own reader.
TEST_CASE("a bone is the same after each shape format", "[TST-OPEN-103][export]") {
    const auto bone = tests::body_part("FJ3368");
    const auto facts = geometry::find_problems(bone);
    const files::ScratchFolder folder;
    const std::string ending = GENERATE(".stl", ".obj", ".ply", ".vtp");
    const std::string in = GENERATE("m", "mm", "inch");
    CAPTURE(ending, in);
    const auto path = folder.path() / ("bone" + ending);
    const auto report = geometry::export_shape(bone, path, {.unit = unit(in)});
    REQUIRE(report);
    CHECK(report.value().triangles == bone.triangles.size());
    CHECK(report.value().points == bone.points.size());
    CHECK(report.value().unit == in);

    const bool states_unit = ending != ".stl";
    CHECK(report.value().lost.empty() == states_unit);
    const auto alone = geometry::import_file(path, {});
    REQUIRE(alone.ok() == states_unit);
    if (!states_unit) CHECK(alone.problem().code == "E-UNIT");
    const auto again = states_unit ? alone : geometry::import_file(path, {.unit = unit(in)});
    REQUIRE(again);
    const auto& surface = again.value().parts.at(0).surface;
    CHECK(farthest(surface, bone) < (ending == ".stl" ? 2e-7 : 1e-15));
    const auto after = geometry::find_problems(surface);
    CHECK(after.closed());
    CHECK(std::abs(after.volume_m3 / facts.volume_m3 - 1.0) < (ending == ".stl" ? 1e-5 : 1e-12));
    if (states_unit && in != "m") {
        CHECK(geometry::import_file(path, {.unit = unit("m")}).problem().code == "E-UNIT");
    }
}

TEST_CASE("PLY files of other programs are read as text and with the highest byte first", "[import]") {
    const auto bone = tests::body_part("FJ3387");
    const files::ScratchFolder folder;
    const auto path = folder.path() / "bone.ply";
    const bool text = GENERATE(true, false);
    const auto data = as_ply(bone, text);
    REQUIRE(files::write_safely(path, data));
    const auto read = geometry::import_file(path, {.unit = unit("m")});
    REQUIRE(read);
    CHECK(farthest(read.value().parts[0].surface, bone) == 0.0);

    std::mt19937 random(4);
    for (int i = 0; i < 50; ++i) {
        REQUIRE(files::write_safely(path, data.substr(0, random() % (data.size() - 8))));
        const auto cut = geometry::import_file(path, {.unit = unit("m")});
        REQUIRE_FALSE(cut);
        CHECK(cut.problem().code == "E-READ");
    }
}

TEST_CASE("a damaged VTP file is refused", "[import]") {
    const files::ScratchFolder folder;
    const auto path = folder.path() / "bone.vtp";
    REQUIRE(geometry::export_shape(tests::body_part("FJ3387"), path, {}));
    const auto data = files::read_all(path).value();
    std::mt19937 random(5);
    for (int i = 0; i < 50; ++i) {
        REQUIRE(files::write_safely(path, data.substr(0, random() % (data.size() - 12))));
        const auto cut = geometry::import_file(path, {.unit = unit("m")});
        REQUIRE_FALSE(cut);
        CHECK(cut.problem().code == "E-READ");
    }
}

TEST_CASE("files that nothing can write are refused before any work", "[export]") {
    const files::ScratchFolder folder;
    CHECK(geometry::check_target(folder.path() / "bone.docx", true).problem().code == "E-EXPORT");
    CHECK(geometry::check_target(folder.path() / "bone.msh", false).problem().code == "E-EXPORT");
    CHECK(geometry::check_target(folder.path() / "bone.msh", true));
    CHECK(geometry::check_target(folder.path() / "bone.stl", true));
    CHECK(geometry::check_target(folder.path() / "bone.step", false));
    CHECK(geometry::check_target(folder.path() / "missing" / "bone.stl", false).problem().code == "E-INPUT");
    const auto bone = tests::body_part("FJ3387");
    CHECK(geometry::export_shape(bone, folder.path() / "bone.stl", {.unit = unit("kg")}).problem().code ==
          "E-UNIT");
}
