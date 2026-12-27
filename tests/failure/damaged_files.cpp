#include <cstring>
#include <format>
#include <limits>
#include <random>

#include "core/files/scratch.hpp"
#include "core/geometry/repair/find.hpp"
#include "tests/anatomy.hpp"

using namespace matrix;

namespace {

/// Saves `data` and reads it as a surface in metres.
Outcome<geometry::Surface> read_as(const std::string& name, const std::string& data) {
    const files::ScratchFolder folder;
    REQUIRE(files::write_safely(folder.path() / name, data).ok());
    return geometry::read_surface(folder.path() / name, units::parse_unit("m").value());
}

void check_refused(const std::string& name, const std::string& data) {
    const auto result = read_as(name, data);
    REQUIRE_FALSE(result.ok());
    CHECK(result.problem().code == "E-READ");
    CHECK(result.problem().text.starts_with(name));
}

std::string binary_stl(const std::string& id) {
    const files::ScratchFolder folder;
    REQUIRE(geometry::write_surface(folder.path() / "part.stl", tests::body_part(id)).ok());
    return files::read_all(folder.path() / "part.stl").value();
}

}  // namespace

TEST_CASE("files of another kind are refused", "[import]") {
    check_refused("empty.stl", "");
    check_refused("empty.obj", "");
    check_refused("bone.step", "ISO-10303-21;");
    const auto text = files::read_all(tests::body_part_file("FJ3387")).value();
    check_refused("bone.stl", text);
    const auto missing = geometry::read_surface("/no/such/bone.stl", units::parse_unit("mm").value());
    REQUIRE_FALSE(missing.ok());
    CHECK(missing.problem().code == "E-READ");
}

TEST_CASE("a damaged binary STL is refused", "[import]") {
    const auto good = binary_stl("FJ3387");
    REQUIRE(read_as("bone.stl", good).ok());
    std::mt19937 random(1);
    for (int i = 0; i < 100; ++i) check_refused("bone.stl", good.substr(0, random() % good.size()));

    auto wrong_count = good;
    ++wrong_count[80];
    check_refused("bone.stl", wrong_count);

    auto no_number = good;
    const float nan = std::numeric_limits<float>::quiet_NaN();
    std::memcpy(no_number.data() + 84 + 50 * 10 + 12, &nan, sizeof nan);
    check_refused("bone.stl", no_number);
}

TEST_CASE("a damaged text STL is refused", "[import]") {
    const auto bone = tests::body_part("FJ3387");
    std::string good = "solid bone\n";
    for (const auto& t : bone.triangles) {
        good += "facet normal 0 0 0\nouter loop\n";
        for (const auto corner : t) {
            const auto& p = bone.points[static_cast<std::size_t>(corner)];
            good += std::format("vertex {} {} {}\n", p[0], p[1], p[2]);
        }
        good += "endloop\nendfacet\n";
    }
    const auto body = good.size();
    good += "endsolid bone\n";
    REQUIRE(read_as("bone.stl", good).ok());

    std::mt19937 random(2);
    for (int i = 0; i < 100; ++i) check_refused("bone.stl", good.substr(0, random() % body));
    check_refused("bone.stl", good.substr(0, body));  // whole triangles only, but the last line is gone

    auto missing_corner = good;
    missing_corner.erase(
        missing_corner.find("vertex"),
        missing_corner.find('\n', missing_corner.find("vertex")) - missing_corner.find("vertex"));
    check_refused("bone.stl", missing_corner);
    auto letter = good;
    letter[letter.find("vertex ") + 8] = 'x';
    check_refused("bone.stl", letter);
}

TEST_CASE("a damaged OBJ is refused or shows holes", "[import]") {
    const auto good = files::read_all(tests::body_part_file("FJ3387")).value();
    const auto points = tests::stated_by_makers("FJ3387");
    REQUIRE(points.volume_cm3 > 0.0);
    check_refused("bone.obj", good + "\nf 1 2 999999\n");
    check_refused("bone.obj", good + "\nf 0 1 2\n");
    check_refused("bone.obj", good + "\nf 1 2 -999999\n");
    check_refused("bone.obj", good + "\nf 1 2\n");
    check_refused("bone.obj", good + "\nf 1 2 x\n");
    check_refused("bone.obj", good + "\nv 1 2\n");
    check_refused("bone.obj", good + "\nv 1 2 nan\n");

    // The format has no last line, so a cut between two lines can only be seen by its holes.
    std::mt19937 random(3);
    std::size_t refused = 0, holes = 0;
    for (int i = 0; i < 100; ++i) {
        const auto result = read_as("bone.obj", good.substr(0, random() % (good.size() - 40)));
        if (!result) {
            CHECK(result.problem().code == "E-READ");
            ++refused;
        } else {
            CHECK_FALSE(geometry::find_problems(result.value()).closed());
            ++holes;
        }
    }
    CHECK(refused > 0);
    CHECK(holes > 0);
}
