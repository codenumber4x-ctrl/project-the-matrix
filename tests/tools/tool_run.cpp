// Running tools with their own names and settings. Shapes: BodyParts3D, read from the anatomy folder.
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <chrono>
#include <thread>

#include "adapters/catalogue/catalogue.hpp"
#include "core/files/atomic_write.hpp"
#include "core/geometry/import/surface.hpp"
#include "core/geometry/mesh/quality.hpp"
#include "core/geometry/mesh/store.hpp"
#include "core/geometry/repair/find.hpp"
#include "tests/anatomy.hpp"
#include "tests/own_folders.hpp"

namespace fs = std::filesystem;
using namespace matrix;
using namespace matrix::adapters;
using Catch::Matchers::ContainsSubstring;

namespace {

/// A tool of the user whose program is this script
Tool scripted(const fs::path& folder, const std::string& script) {
    fs::create_directories(folder);
    REQUIRE(files::write_safely(folder / "tool.sh", "#!/bin/sh\n" + script));
    fs::permissions(folder / "tool.sh", fs::perms::owner_all);
    REQUIRE(files::write_safely(folder / "plugin.yaml",
                                "name: scripted\nversion: 1\nadds: [tool]\ntool:\n  does: a test\n"
                                "  program: ./tool.sh\n  window: tool.sh\n  ask_version: [--version]\n"));
    const auto linked = link_tool("scripted", folder);
    if (!linked) FAIL(linked.problem().text);
    return find_tool("scripted").value();
}

/// Sets a variable of the environment while it lives
struct Setting {
    std::string name, before;
    bool was_set;
    Setting(const char* which, const char* value) : name(which), was_set(std::getenv(which) != nullptr) {
        if (was_set) before = std::getenv(which);
        value != nullptr ? ::setenv(which, value, 1) : ::unsetenv(which);
    }
    ~Setting() { was_set ? ::setenv(name.c_str(), before.c_str(), 1) : ::unsetenv(name.c_str()); }
    Setting(const Setting&) = delete;
    Setting& operator=(const Setting&) = delete;
};

}  // namespace

TEST_CASE("fTetWild is called with its own settings", "[ftetwild][catalogue]") {
    const tests::OwnFolders own;
    const auto tool = find_tool("ftetwild").value();
    const auto known = catalogue_of(*tool);
    if (!known) FAIL(known.problem().text);
    const auto mesh = find_feature(*known.value(), "mesh").value();
    CHECK(mesh["settings"].size() > 20);

    const auto shape = tests::body_part("FJ3365");
    const auto source = own.path() / "femur.stl", target = own.path() / "femur.msh";
    REQUIRE(geometry::write_surface(source, shape));
    // The new surface stays within 0.1 % of the diagonal, 0.5 mm.
    const Json values{{"lr", 0.1}, {"epsr", 0.001}, {"no-binary", true}, {"max-threads", 1}};
    CHECK_FALSE(check_values(mesh, values));
    CHECK(check_values(mesh, {{"epsrr", 0.001}})->text.find("\"epsr\"") != std::string::npos);
    Progress nobody;
    const auto done = tool->call(
        {.function = "mesh", .values = values, .source = source.string(), .target = target.string()}, mesh,
        nobody);
    if (!done) FAIL(done.problem().text);
    const auto solid = geometry::read_msh(target);
    if (!solid) FAIL(solid.problem().text);
    CHECK_THAT(geometry::check_quality(solid.value()).volume_m3,
               Catch::Matchers::WithinRel(geometry::find_problems(shape).volume_m3, 0.03));
}

TEST_CASE("a tool that takes long can be stopped", "[plugin][process]") {
    const tests::OwnFolders own;
    const auto tool =
        scripted(own.path() / "slow", "[ \"$1\" = --version ] && echo 1 && exit\necho begun\nsleep 60\n");
    Progress progress;
    std::string heard;
    progress.tell = [&](double, const std::string& line) {
        heard += line;
        progress.stop = true;
    };
    const auto begin = std::chrono::steady_clock::now();
    const auto done = tool->run({"work"}, own.path(), kNoLimit, progress);
    CHECK(done.problem().code == "E-TOOL");
    CHECK(heard == "begun");
    CHECK(std::chrono::steady_clock::now() - begin < std::chrono::seconds(20));
}

TEST_CASE("a tool's own window works on a copy, and changes are kept beside the original",
          "[plugin][window]") {
    const tests::OwnFolders own;
    const auto tool = scripted(own.path() / "editor",
                               "[ \"$1\" = --version ] && echo 1 && exit\necho changed > \"$1\"\necho new > "
                               "\"$(dirname \"$1\")/extra.txt\"\n");
    const auto file = own.path() / "work.txt";
    REQUIRE(files::write_safely(file, "first\n"));
    Progress nobody;
    {
        const Setting x("DISPLAY", nullptr), wayland("WAYLAND_DISPLAY", nullptr);
        CHECK_THAT(tool->open_window(file, nobody).problem().text, ContainsSubstring("no screen"));
    }
    const Setting x("DISPLAY", ":99");  // the script draws nothing
    const auto done = tool->open_window(file, nobody);
    if (!done) FAIL(done.problem().text);
    CHECK(done.value().value["changed"].size() == 2);
    CHECK(files::read_all(file).value() == "first\n");
    CHECK(files::read_all(own.path() / "work-from-scripted.txt").value() == "changed\n");
    CHECK(files::read_all(own.path() / "extra-from-scripted.txt").value() == "new\n");

    REQUIRE(tool->open_window(file, nobody));
    CHECK(fs::exists(own.path() / "work-from-scripted-2.txt"));
    CHECK(tool->open_window(own.path() / "none.txt", nobody).problem().code == "E-NOTFOUND");
}
