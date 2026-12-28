// Goes through the program's own list of formats, so that a new one is tested by itself.
#include <algorithm>
#include <random>

#include "adapters/commands/file_commands.hpp"
#include "core/files/atomic_write.hpp"
#include "core/files/scratch.hpp"
#include "core/geometry/formats/table.hpp"
#include "core/geometry/single_file.hpp"
#include "tests/mesh_of.hpp"

using namespace matrix;
namespace fs = std::filesystem;

namespace {

const std::optional<units::Unit> kMillimetre = units::parse_unit("mm").value();

/// Of the size of the part. STL and the CAD files hold fewer digits.
double exactness(const std::string& ending) { return ending == ".stl" ? 1e-6 : 1e-8; }

std::vector<std::string> shape_endings() {
    std::vector<std::string> endings{".step", ".stp", ".iges", ".igs", ".brep"};
    for (const auto& format : geometry::formats::all_formats()) {
        if (format.write_shape) endings.push_back(format.ending);
    }
    return endings;
}

std::vector<std::string> mesh_endings() {
    std::vector<std::string> endings;
    for (const auto& format : geometry::formats::all_formats()) {
        if (format.write_mesh) endings.push_back(format.ending);
    }
    return endings;
}

geometry::Imported read_again(const fs::path& file) {
    auto alone = geometry::import_file(file, {});
    if (!alone && alone.problem().code == "E-UNIT") {
        alone = geometry::import_file(file, {.unit = kMillimetre});
    }
    if (!alone) FAIL(alone.problem().text);
    return std::move(alone.value());
}

void write(const fs::path& file, const std::string& bytes) { REQUIRE(files::write_safely(file, bytes)); }

/// Refused with a way out, or taken with a word about what is wrong.
void is_noticed(const fs::path& file, bool must_refuse) {
    const auto found = geometry::check_file(file, kMillimetre);
    const auto alone = !found && found.problem().code == "E-UNIT" ? geometry::check_file(file, {}) : found;
    if (alone) {
        CHECK_FALSE(must_refuse);
        CHECK(alone.value().problems.size() + alone.value().warnings.size() > 0);
        return;
    }
    CHECK(alone.problem().code.starts_with("E-"));
    CHECK_FALSE(alone.problem().text.empty());
    CHECK_FALSE(alone.problem().fix.empty());
}

}  // namespace

TEST_CASE("TST-OPEN-130 every shape format, there and back", "[export][opencascade]") {
    commands::add_file_tools();
    const auto bone = tests::body_part("FJ3387");
    const auto before = geometry::find_problems(bone);
    const files::ScratchFolder folder;
    for (const auto& ending : shape_endings()) {
        CAPTURE(ending);
        const auto file = folder.path() / ("bone" + ending);
        REQUIRE(geometry::export_shape(bone, file, {.unit = kMillimetre}));
        const auto skin = geometry::joined(read_again(file));
        const auto after = geometry::find_problems(skin);
        CHECK(skin.triangles.size() == bone.triangles.size());
        CHECK(after.closed());
        CHECK(std::abs(after.volume_m3 / before.volume_m3 - 1.0) < 10 * exactness(ending));
        CHECK(geometry::length(after.low - before.low) < exactness(ending));
        CHECK(geometry::length(after.high - before.high) < exactness(ending));
    }
}

TEST_CASE("TST-OPEN-130 every mesh format, there and back", "[export][ftetwild]") {
    auto bone = tests::mesh_of(tests::body_part("FJ3387"), 20.0, 2.0);
    geometry::Region low{.name = "low", .tets = {}, .faces = {}, .points = {}};
    for (std::int32_t i = 0; i < 20; ++i) low.points.push_back(i);
    bone.regions = {low};
    const files::ScratchFolder folder;
    for (const auto& ending : mesh_endings()) {
        CAPTURE(ending);
        const auto file = folder.path() / ("bone" + ending);
        const auto report = geometry::export_mesh(bone, file, {.unit = kMillimetre});
        REQUIRE(report);
        const auto again = read_again(file);
        REQUIRE(again.parts.size() == 1);
        REQUIRE(again.parts[0].mesh);
        const auto& mesh = *again.parts[0].mesh;
        REQUIRE(mesh.points.size() == bone.points.size());
        CHECK(mesh.tets == bone.tets);
        double farthest = 0.0;
        for (std::size_t i = 0; i < mesh.points.size(); ++i) {
            farthest = std::max(farthest, geometry::length(mesh.points[i] - bone.points[i]));
        }
        CHECK(farthest < exactness(ending));
        if (report.value().lost.empty()) {
            REQUIRE(mesh.regions.size() == 1);
            CHECK(mesh.regions[0].name == "low");
            auto points = mesh.regions[0].points;
            std::ranges::sort(points);
            CHECK(points == low.points);
        }
    }
}

TEST_CASE("TST-OPEN-130 files that are empty, cut short, or of another kind", "[import][opencascade]") {
    commands::add_file_tools();
    const auto bone = tests::body_part("FJ3387");
    const auto solid = tests::mesh_of(bone, 20.0, 2.0);
    const files::ScratchFolder folder;
    const auto shapes = shape_endings();
    auto endings = shapes;
    for (const auto& ending : mesh_endings()) endings.push_back(ending);
    std::mt19937 random(1);
    std::string noise;
    for (int i = 0; i < 5000; ++i) noise.push_back(static_cast<char>(random() % 256));
    for (const auto& ending : endings) {
        const bool is_shape = std::ranges::find(shapes, ending) != shapes.end();
        const auto good = folder.path() / ("good" + ending), bad = folder.path() / ("bad" + ending);
        REQUIRE((is_shape ? geometry::export_shape(bone, good, {}) : geometry::export_mesh(solid, good, {})));
        const std::string bytes = files::read_all(good).value();
        for (const double share : {0.0, 0.1, 0.5, 0.9}) {
            CAPTURE(ending, share);
            write(bad, bytes.substr(0, static_cast<std::size_t>(share * static_cast<double>(bytes.size()))));
            is_noticed(bad, share == 0.0);
        }
        for (const std::string& other : {std::string("Not a shape at all\n"), noise}) {
            CAPTURE(ending, other.substr(0, 10));
            write(bad, other);
            is_noticed(bad, true);
        }
    }
}
