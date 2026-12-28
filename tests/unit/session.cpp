#include "core/commands/session.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "tests/project_of_test.hpp"

using namespace matrix;
using namespace matrix::tests;
using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::StartsWith;
using Catch::Matchers::WithinRel;

TEST_CASE("TST-CORE-101: create, save, and open give identical text", "[session]") {
    ProjectOfTest project;
    CHECK(project.file("project.yaml") ==
          "format: 1\nname: arm\nunits:\n  show: [mm, N, MPa]\nsolver: febio\n");
    project.put({{"name", "biceps"}, {"settings", {{"units", "mm"}}}});
    project.run("SetParameter",
                {{"name", "hand_load"}, {"value", "20 N"}, {"meaning", "Weight in the hand"}});
    project.write("studies/lift.yaml", kLift);
    project.run("SaveProject");
    const auto before = all_texts(project.folder());
    CHECK(before.size() == 2);
    project.session.close();
    CHECK_FALSE(project.session.is_open());
    project.run("OpenProject", {{"path", project.folder().string()}});
    project.run("SaveProject");
    CHECK(all_texts(project.folder()) == before);
}

TEST_CASE("inputs are checked before a command starts", "[session]") {
    ProjectOfTest project;
    project.put({{"name", "biceps"}});
    const auto before = project.file("project.yaml");
    const auto lines = project.session.history().size();
    const auto [name, inputs, code, words] = GENERATE(table<std::string, Json, std::string, std::string>(
        {{"RenameItm", {}, "E-INPUT", "Did you mean \"RenameItem\"?"},
         {"RenameItem", {{"item", "biceps"}}, "E-INPUT", "RenameItem needs name"},
         {"RenameItem", {{"itm", "biceps"}, {"name", "x"}}, "E-INPUT", "Did you mean \"item\"?"},
         {"RenameItem", {{"item", "bicep"}, {"name", "x"}}, "E-NOTFOUND", "Did you mean \"biceps\"?"},
         {"RenameItem", {{"item", 5}, {"name", "x"}}, "E-INPUT", "item must be the name"},
         {"SuppressItem", {{"item", "biceps"}, {"on", "maybe"}}, "E-INPUT", "must be yes or no"},
         {"Undo", {{"steps", 1.5}}, "E-INPUT", "whole number"},
         {"Undo", {{"steps", 100}}, "E-INPUT", "can be undone"},
         {"TakeItems",
          {{"project", "x"}, {"items", "a"}, {"how", "cpy"}},
          "E-INPUT",
          "Did you mean \"copy\"?"},
         {"AddComment", {{"text", "x"}, {"time", "5"}}, "E-UNIT", "must be a time"},
         {"AddComment", {{"text", "x"}, {"time", "5 mm"}}, "E-UNIT", "must be a time"}}));
    const auto problem = project.refused(name, inputs);
    CHECK(problem.code == code);
    CHECK_THAT(problem.text, ContainsSubstring(words));
    CHECK_FALSE(problem.fix.empty());
    CHECK(project.file("project.yaml") == before);
    CHECK(project.session.history().size() == lines);
}

TEST_CASE("commands that need a project say so", "[session]") {
    add_commands_once();
    const ConfigFolder config;
    Session session("test");
    CHECK(session.execute({"ShowInfo", {}}).problem().text == "No project is open");
    CHECK(session.undo().problem().text == "No project is open");
    CHECK(session.items().empty());
    CHECK_FALSE(session.can_undo());
    CHECK(session.execute({"ConvertUnit", {{"value", "30N/cm2"}, {"unit", "MPa"}}}).value().value["value"] ==
          0.3);
    CHECK(session.put({}).problem().code == "E-INPUT");  // only a command may do this
}

TEST_CASE("a value of a study is changed and nothing else", "[session]") {
    ProjectOfTest project;
    project.write("studies/lift.yaml", kLift);
    const auto after = [&](const std::string& old, const std::string& now) {
        std::string text = kLift;
        return text.replace(text.find(old), old.size(), now);
    };
    project.run("SetValue", {{"item", "lift"}, {"name", "steps[0].conditions[1].value"}, {"value", "30 N"}});
    CHECK(project.file("studies/lift.yaml") == after("20 N", "30 N"));
    // The same in one address, as the command line writes it
    project.run("SetValue", {{"item", "lift.steps[press].conditions[1].value"}, {"value", "20 N"}});
    CHECK(project.file("studies/lift.yaml") == kLift);
    // The same bytes for a number and its text
    project.run("SetValue", {{"item", "lift.steps[0].settings.steps"}, {"value", 7}});
    const auto from_python = project.file("studies/lift.yaml");
    project.run("Undo");
    project.run("SetValue", {{"item", "study-1.steps[0].settings.steps"}, {"value", "7"}});
    CHECK(project.file("studies/lift.yaml") == from_python);
    CHECK(from_python == after("steps: 5", "steps: 7"));

    const auto refuse = [&](const std::string& place, const Json& value) {
        const auto problem =
            project.refused("SetValue", {{"item", "lift"}, {"name", place}, {"value", value}});
        return problem.code + ": " + problem.text;
    };
    CHECK_THAT(refuse("steps[0].conditions[1].value", "30"), StartsWith("E-UNIT"));
    CHECK_THAT(refuse("steps[0].conditions[1].value", "30 mm"), StartsWith("E-UNIT"));
    CHECK_THAT(refuse("steps[0].conditions[1].value", "hand"), StartsWith("E-INPUT"));
    CHECK_THAT(refuse("steps[0].settings.steps", "many"), StartsWith("E-INPUT"));
    CHECK_THAT(refuse("steps[0].sovler", "febio"), ContainsSubstring("Did you mean \"solver\"?"));
    CHECK_THAT(refuse("steps[4].solver", "febio"), StartsWith("E-NOTFOUND"));
    CHECK_THAT(refuse("steps[0", "febio"), StartsWith("E-INPUT"));
    CHECK(project.refused("SetValue", {{"item", "lft.study"}, {"value", "x"}}).code == "E-NOTFOUND");
    CHECK(project.file("studies/lift.yaml") == from_python);

    project.run("DeleteItem", {{"item", "lift.steps[0].conditions[0]"}});
    CHECK_THAT(project.file("studies/lift.yaml"), !ContainsSubstring("biceps.origin"));
    CHECK_THAT(project.file("studies/lift.yaml"), ContainsSubstring("# in the hand"));
}

TEST_CASE("settings of an item without a file are changed in the project", "[session]") {
    ProjectOfTest project;
    project.put({{"name", "biceps"},
                 {"settings", {{"units", "mm"}, {"pose", {{"move", {"0 mm", "0 mm", "0 mm"}}}}}}});
    project.run("SetValue", {{"item", "biceps.pose.move[2]"}, {"value", "5 mm"}});
    CHECK(project.item("biceps").settings["pose"]["move"][2] == "5 mm");
    project.run("SetValue", {{"item", "biceps"}, {"name", "colour"}, {"value", "red"}});
    CHECK_THAT(project.warnings.at(0).text, ContainsSubstring("new field"));
    CHECK(project.item("biceps").settings["colour"] == "red");
    CHECK(project.refused("SetValue", {{"item", "biceps.pose.move[2]"}, {"value", "5"}}).code == "E-UNIT");
    CHECK(project.refused("SetValue", {{"item", "project.items"}, {"value", "5"}}).code == "E-INPUT");
    project.run("SetValue", {{"item", "project"}, {"name", "description"}, {"value", "Two: bones"}});
    CHECK_THAT(project.file("project.yaml"), ContainsSubstring("\ndescription: \"Two: bones\"\n"));
}

// TST-EDIT-101 without its run, which belongs to the engine. A stand-in run is marked here.
TEST_CASE("part of TST-EDIT-101: edit and undo", "[session]") {
    ProjectOfTest project;
    project.put({{"name", "biceps"}});
    project.write("studies/lift.yaml", kLift);
    project.put({{"kind", "mesh"}, {"name", "biceps mesh"}, {"parent", "part-1"}});
    project.put({{"kind", "run"}, {"name", "run 1"}, {"parent", "study-1"}});
    const auto before = all_texts(project.folder());
    project.run("SaveProject");

    project.run("DuplicateItem", {{"item", "lift"}, {"name", "lift heavy"}});
    std::string copy = kLift;
    copy.replace(copy.find("study: lift"), 11, "study: lift heavy");
    CHECK(project.file("studies/lift_heavy.yaml") == copy);
    project.run("SuppressItem", {{"item", "biceps"}});
    CHECK(project.item("biceps").suppressed);
    CHECK(project.item("run 1").state == "out_of_date");
    CHECK(project.item("biceps mesh").state == "ok");  // it has the same shape as before
    project.run("TagItem", {{"item", "biceps"}, {"tags", "left, arm, left"}});
    CHECK(project.item("biceps").tags == std::vector<std::string>{"left", "arm"});
    project.run("AddComment", {{"item", "biceps"}, {"text", "Volume from a scan"}, {"time", "0.6 s"}});
    CHECK(project.session.settings()["comments"].dump() ==
          R"([{"on":"part-1","text":"Volume from a scan","time":"0.6 s"}])");
    project.run("DeleteItem", {{"item", "biceps"}});
    CHECK_THAT(project.warnings.at(0).text, ContainsSubstring("still speaks of biceps"));
    CHECK(project.session.find("biceps mesh").problem().code == "E-NOTFOUND");
    CHECK(project.session.items().size() == 3);
    project.run("DeleteItem", {{"item", "lift heavy"}});
    CHECK(project.file("studies/lift_heavy.yaml") == "(no file)");

    project.run("Undo", {{"steps", 6}});
    CHECK(all_texts(project.folder()) == before);
    CHECK(project.item("run 1").state == "ok");
}

TEST_CASE("what no longer fits is marked, and undo makes it fit again", "[session]") {
    ProjectOfTest project;
    project.put({{"name", "biceps"}, {"settings", {{"units", "mm"}, {"length", "2 * long"}}}});
    project.put({{"name", "femur"}});
    project.run("SetParameter", {{"name", "long"}, {"value", "10 mm"}});
    project.write("studies/lift.yaml", kLift);
    project.put({{"kind", "mesh"}, {"name", "biceps mesh"}, {"parent", "part-1"}});
    project.put({{"kind", "mesh"}, {"name", "femur mesh"}, {"parent", "part-2"}});
    project.put({{"kind", "run"}, {"name", "run 1"}, {"parent", "study-1"}});
    const auto states = [&] {
        return project.item("biceps mesh").state + " " + project.item("femur mesh").state + " " +
               project.item("run 1").state;
    };
    CHECK(states() == "ok ok ok");
    const auto check = [&](const std::string& name, const Json& inputs, const std::string& expected) {
        CAPTURE(name, inputs.dump());
        project.run(name, inputs);
        CHECK(states() == expected);
        project.run("Undo");
        CHECK(states() == "ok ok ok");
    };
    check("SetValue", {{"item", "biceps.units"}, {"value", "cm"}}, "out_of_date ok out_of_date");
    check("SetValue", {{"item", "femur.units"}, {"value", "cm"}}, "ok out_of_date ok");
    check("SetMaterial", {{"region", "biceps"}, {"material", "compact bone"}}, "ok ok out_of_date");
    check("SetValue", {{"item", "lift.steps[0].conditions[1].value"}, {"value", "9 N"}}, "ok ok out_of_date");
    check("SetValue", {{"item", "lift"}, {"name", "study"}, {"value", "raise"}}, "ok ok ok");
    check("SetParameter", {{"name", "long"}, {"value", "11 mm"}}, "out_of_date ok out_of_date");
    check("TagItem", {{"item", "biceps"}, {"tags", "a"}}, "ok ok ok");
    check("RenameItem", {{"item", "femur"}, {"name", "thigh"}}, "ok ok ok");

    project.run("SetMaterial", {{"region", "biceps"}, {"material", "compact bone"}});
    CHECK_THAT(project.item("run 1").note, ContainsSubstring("biceps was changed"));
    project.put({{"id", "run-1"}, {"kind", "run"}, {"name", "run 1"}, {"parent", "study-1"}});
    CHECK(states() == "ok ok ok");
    project.run("EditMaterial", {{"material", "compact bone"}, {"values", {{"density", "2000 kg/m^3"}}}});
    CHECK(states() == "ok ok out_of_date");
}

TEST_CASE("a new name reaches the studies that use the old one", "[session]") {
    ProjectOfTest project;
    project.put({{"name", "biceps"}});
    project.write("studies/lift.yaml", kLift);
    project.run("ShowInfo");
    project.run("RenameItem", {{"item", "biceps"}, {"name", "left arm"}});
    CHECK_THAT(project.file("studies/lift.yaml"), ContainsSubstring("part: {name: left arm}"));
    CHECK_THAT(project.file("studies/lift.yaml"), ContainsSubstring("where: left arm.origin}"));
    CHECK(project.warnings.size() == 1);
    project.run("RenameItem", {{"item", "lift"}, {"name", "raise"}});
    CHECK(project.file("studies/lift.yaml") == "(no file)");
    CHECK_THAT(project.file("studies/raise.yaml"), ContainsSubstring("study: raise  # the first one"));
    CHECK(project.item("raise").file == "studies/raise.yaml");
    project.put({{"name", "femur"}});
    CHECK_THAT(project.refused("RenameItem", {{"item", "femur"}, {"name", "left arm"}}).text,
               ContainsSubstring("already"));
    CHECK(project.refused("RenameItem", {{"item", "femur"}, {"name", ""}}).code == "E-INPUT");
    project.run("Undo", {{"steps", 3}});
    CHECK(project.file("studies/lift.yaml") == kLift);
}

TEST_CASE("an ID is never given twice", "[session]") {
    ProjectOfTest project;
    CHECK(project.put({{"name", "a"}}) == "part-1");
    CHECK(project.put({{"name", "b"}}) == "part-2");
    project.run("DeleteItem", {{"item", "b"}});
    CHECK(project.put({{"name", "c"}}) == "part-3");
    // Taken back, it was never there. So the same actions give the same IDs.
    project.run("Undo", {{"steps", 2}});
    CHECK(project.put({{"name", "d"}}) == "part-3");
    CHECK_FALSE(project.session.can_redo());
}

TEST_CASE("parameters have values, formulas, and users", "[session]") {
    ProjectOfTest project;
    project.run("SetParameter",
                {{"name", "hand_load"}, {"value", "20 N"}, {"meaning", "Weight in the hand"}});
    project.run("SetParameter", {{"name", "arm_length"}, {"value", "282 mm"}});
    const auto torque =
        project.run("SetParameter", {{"name", "torque"}, {"value", "hand_load * arm_length"}});
    CHECK_THAT(torque["value"].get<double>(), WithinRel(5.64, 1e-12));
    CHECK(torque["unit"] == "N*m");
    CHECK_THAT(
        project.file("project.yaml"),
        ContainsSubstring("parameters:\n  hand_load: {value: 20 N, meaning: Weight in the hand}\n"
                          "  arm_length: {value: 282 mm}\n  torque: {value: hand_load * arm_length}\n"));
    project.write("studies/lift.yaml", kLift);
    project.run("SetValue", {{"item", "lift.steps[0].conditions[1].value"}, {"value", "2 * hand_load"}});
    CHECK(project.run("SetParameter", {{"name", "hand_load"}, {"value", "25 N"}})["used_in"] ==
          Json{"study-1"});

    const auto before = project.file("project.yaml");
    const auto refuse = [&](const std::string& name, const std::string& value) {
        const auto problem = project.refused("SetParameter", {{"name", name}, {"value", value}});
        return problem.code + ": " + problem.text;
    };
    CHECK_THAT(refuse("hand_load", "torque / arm_length"), ContainsSubstring("circle"));
    CHECK_THAT(refuse("x", "hand_load + arm_length"), StartsWith("E-UNIT"));
    CHECK_THAT(refuse("mm", "5"), ContainsSubstring("cannot be the name"));
    CHECK_THAT(refuse("x", ""), StartsWith("E-INPUT"));
    CHECK_THAT(project.refused("DeleteItem", {{"item", "project.parameters.hand_load"}}).text,
               ContainsSubstring("is used in study-1"));
    CHECK(project.file("project.yaml") == before);
}

TEST_CASE("materials come from the library, and each change has a new version", "[session]") {
    ProjectOfTest project;
    project.put({{"name", "femur"}});
    project.run("SetMaterial", {{"region", "femur"}, {"material", "compact bone"}});
    CHECK(project.item("femur").settings["material"] == "material-1");
    CHECK(project.item("compact bone").file == "materials/compact_bone.yaml");
    CHECK(project.run("EditMaterial",
                      {{"material", "compact bone"}, {"values", "density=2000 kg/m^3"}})["version"] == 2);
    const auto text = project.file("materials/compact_bone.yaml");
    CHECK_THAT(text, ContainsSubstring("version: 2\ndensity:\n  value: 2000 kg/m^3\n  source: https"));
    CHECK(project.refused("EditMaterial", {{"material", "compact bone"}, {"values", {{"density", "5 N"}}}})
              .code == "E-UNIT");
    CHECK_THAT(project.refused("SetMaterial", {{"region", "femur"}, {"material", "compct bone"}}).text,
               ContainsSubstring("Did you mean \"compact bone\"?"));
    CHECK(project.file("materials/compact_bone.yaml") == text);

    project.run("EditMaterial", {{"material", "steel"},
                                 {"values",
                                  {{"density", {{"value", "7850 kg/m^3"}, {"source", "a table"}}},
                                   {"mechanical.parameters.youngs_modulus", "210 GPa"}}}});
    CHECK_THAT(
        project.file("materials/steel.yaml"),
        StartsWith("name: steel\nversion: 1\ndensity: {value: 7850 kg/m^3, source: a table}\nmechanical:"));
    REQUIRE(project.warnings.size() == 1);
    CHECK_THAT(project.warnings[0].text, ContainsSubstring("youngs_modulus has no source"));
}

TEST_CASE("project settings are written, and empty text removes them", "[session]") {
    ProjectOfTest project;
    project.run("SetProjectSettings", {{"author", "A. Person"},
                                       {"units", "cm, kN"},
                                       {"private", true},
                                       {"settings", {{"saving.copy_every", "5"}}}});
    CHECK(project.session.settings()["author"] == "A. Person");
    CHECK(project.session.settings()["units"]["show"] == Json{"cm", "kN"});
    CHECK(project.session.settings()["settings"]["saving.copy_every"] == 5);
    project.run("SetProjectSettings", {{"author", ""}});
    CHECK_FALSE(project.session.settings().contains("author"));
    CHECK(project.refused("SetProjectSettings", {{"units", "cm, qq"}}).code == "E-UNIT");
    CHECK(project.refused("SetProjectSettings", {{"settings", {{"saving.mod", "x"}}}}).code == "E-NOTFOUND");
}

TEST_CASE("listeners hear what changed", "[session]") {
    ProjectOfTest project;
    std::vector<ChangeEvent> events;
    const int token = project.session.subscribe([&](const ChangeEvent& event) {
        // A listener may read, and may even send commands.
        CHECK(project.session.is_open());
        CHECK(project.session.execute({"ShowInfo", {}}).ok());
        events.push_back(event);
    });
    project.put({{"name", "biceps"}});
    project.run("RenameItem", {{"item", "biceps"}, {"name", "arm"}});
    CHECK_FALSE(project.session.execute({"RenameItem", {{"item", "no"}, {"name", "x"}}}).ok());
    project.run("SetParameter", {{"name", "x"}, {"value", "1 N"}});
    project.run("Undo", {{"steps", 2}});
    REQUIRE(events.size() == 4);
    CHECK(events[1].command == "RenameItem");
    CHECK(events[1].items == std::vector<std::string>{"part-1"});
    CHECK(events[3].command == "undo");
    CHECK(events[3].items == std::vector<std::string>{"part-1"});
    project.session.unsubscribe(token);
    project.run("Redo");
    CHECK(events.size() == 4);
}
