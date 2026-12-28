// Files that moved, and items from another project. The shapes are copies of a real bone and muscle.
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <fstream>

#include "core/files/fingerprint.hpp"
#include "tests/anatomy.hpp"
#include "tests/project_of_test.hpp"

using namespace matrix;
using namespace matrix::tests;
using Catch::Matchers::ContainsSubstring;
namespace fs = std::filesystem;

namespace {

/// As ImportFile does it: a copy in geometry/, and an item.
void add_part(ProjectOfTest& project, const std::string& name, const std::string& file) {
    fs::create_directories(project.folder() / "geometry");
    fs::copy_file(body_part_file(file), project.folder() / "geometry" / (file + ".obj"));
    project.put({{"name", name}, {"file", "geometry/" + file + ".obj"}, {"settings", {{"units", "mm"}}}});
}

}  // namespace

TEST_CASE("TST-EDIT-109: moved files are found by their fingerprint", "[taking]") {
    ProjectOfTest project;
    add_part(project, "femur", "FJ3365");
    add_part(project, "biceps", "FJ1478");
    CHECK_THAT(project.file("project.yaml"),
               ContainsSubstring("sha256: " + files::fingerprint(body_part_file("FJ3365")).value()));
    const auto away = project.config.path() / "away";
    fs::create_directories(away / "deep");
    fs::rename(project.folder() / "geometry/FJ3365.obj", away / "deep/thigh.obj");
    fs::rename(project.folder() / "geometry/FJ1478.obj", away / "muscle.obj");
    std::ofstream(away / "FJ3365.obj") << "a false one with the same name";
    project.session.close();
    project.run("OpenProject", {{"path", project.folder().string()}});
    CHECK(project.item("femur").state == "missing");
    CHECK(project.session.problems().size() == 2);
    // Tagging it does not write down that it is missing.
    project.run("TagItem", {{"item", "femur"}, {"tags", "x"}});
    CHECK_THAT(project.file("project.yaml"), !ContainsSubstring("missing"));

    CHECK(project.run("FindMissingFiles")["missing"].size() == 2);
    const auto found = project.run("FindMissingFiles", {{"folder", away.string()}})["missing"];
    CHECK(found[0]["found"] == (away / "deep/thigh.obj").string());
    CHECK(project.warnings.empty());
    CHECK(project.item("femur").state == "ok");
    CHECK(project.session.problems().empty());
    CHECK(files::fingerprint(project.folder() / "geometry/FJ1478.obj").value() ==
          files::fingerprint(body_part_file("FJ1478")).value());
}

// Part of TST-EDIT-102: the twitch needs the engine.
TEST_CASE("part of TST-EDIT-102: items come from another project with what they need", "[taking]") {
    ProjectOfTest project;
    add_part(project, "biceps", "FJ1478");
    project.run("SetMaterial", {{"region", "biceps"}, {"material", "compact bone"}});
    project.run("SetParameter", {{"name", "half"}, {"value", "10 N"}});
    project.run("SetParameter", {{"name", "hand_load"}, {"value", "2 * half"}});
    project.run("SetParameter", {{"name", "unused"}, {"value", "1 N"}});
    project.write("studies/lift.yaml", kLift);
    project.run("SetValue", {{"item", "lift.steps[0].conditions[1].value"}, {"value", "hand_load"}});
    const auto source = all_texts(project.folder());
    const auto first = project.folder();

    const auto second = project.config.path() / "second.matrix";
    project.run("NewProject", {{"path", second.string()}});
    project.put({{"name", "biceps"}});
    const auto before = files::read_all(second / "project.yaml").value();
    const auto taken = project.run("TakeItems", {{"project", first.string()}, {"items", "lift"}})["items"];
    CHECK(taken.size() == 3);
    CHECK(taken["part-1"] == "part-2");
    CHECK(project.item("part-2").name == "biceps-2");
    CHECK(project.item("part-2").settings["material"] == "material-1");
    CHECK(files::fingerprint(second / "geometry/FJ1478.obj").ok());
    CHECK_THAT(project.session.text("studies/lift.yaml").value(),
               ContainsSubstring("part: {name: biceps-2}"));
    CHECK_THAT(project.session.text("studies/lift.yaml").value(),
               ContainsSubstring("value: hand_load}  # in the hand"));
    CHECK(project.session.settings()["parameters"].dump() ==
          R"({"half":{"value":"10 N"},"hand_load":{"value":"2 * half"}})");
    CHECK(all_texts(first) == source);
    project.run("Undo");
    CHECK(files::read_all(second / "project.yaml").value() == before);
    CHECK_FALSE(fs::exists(second / "studies/lift.yaml"));

    // A link has no copy of the shape, and says when the other one changed.
    project.run(
        "TakeItems",
        {{"project", first.string()}, {"items", "biceps"}, {"how", "link"}, {"if_exists", "replace"}});
    CHECK(project.item("biceps").file == "../arm.matrix/geometry/FJ1478.obj");
    CHECK(project.item("biceps").state == "ok");
    std::ofstream(first / "geometry/FJ1478.obj", std::ios::app) << "# changed\n";
    project.session.close();
    project.run("OpenProject", {{"path", second.string()}});
    CHECK(project.item("biceps").state == "out_of_date");

    CHECK_THAT(project.refused("TakeItems", {{"project", second.string()}, {"items", "biceps"}}).text,
               ContainsSubstring("open project itself"));
    CHECK(project.refused("TakeItems", {{"project", first.string()}, {"items", "nobody"}}).code ==
          "E-NOTFOUND");
    CHECK(project.refused("TakeItems", {{"project", "/no/such"}, {"items", "biceps"}}).code == "E-NOTFOUND");
    project.run("SetParameter", {{"name", "half"}, {"value", "11 N"}});
    CHECK_THAT(project.refused("TakeItems", {{"project", first.string()}, {"items", "lift"}}).text,
               ContainsSubstring("half has another value"));
}

TEST_CASE("a new project may start from another one", "[taking]") {
    ProjectOfTest project;
    add_part(project, "biceps", "FJ1478");
    project.write("runs/run-1/result.txt", "large");
    const auto second = project.config.path() / "second.matrix";
    project.run("NewProject", {{"path", second.string()}, {"start_from", project.folder().string()}});
    CHECK(project.session.settings()["name"] == "second");
    CHECK(project.item("biceps").state == "ok");
    CHECK_FALSE(fs::exists(second / "runs"));
    CHECK(project.session.history().size() == 1);
    CHECK_FALSE(project.session.can_undo());
}
