#include "core/commands/history.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <fstream>
#include <random>

#include "tests/project_of_test.hpp"

using namespace matrix;
using namespace matrix::tests;
using Catch::Matchers::ContainsSubstring;

namespace {

std::size_t one_of(std::mt19937& random, std::size_t count) {
    return std::uniform_int_distribution<std::size_t>(0, count - 1)(random);
}

/// One random edit. Some do not fit and are refused, which must leave no trace.
void edit(ProjectOfTest& project, std::mt19937& random, int round) {
    const auto items = project.session.items();
    const auto item = items.empty() ? Item{} : items[one_of(random, items.size())];
    const std::string name = "name " + std::to_string(round);
    const std::vector<Command> commands{
        {"PutItem", {{"fields", {{"name", name}, {"settings", {{"units", "mm"}, {"size", round}}}}}}},
        {"PutItem", {{"fields", {{"name", name}, {"kind", "mesh"}, {"parent", item.id}}}}},
        {"RenameItem", {{"item", item.id}, {"name", name}}},
        {"TagItem", {{"item", item.id}, {"tags", {name, "left"}}}},
        {"SuppressItem", {{"item", item.id}, {"on", round % 2 == 0}}},
        {"DuplicateItem", {{"item", item.id}}},
        {"AddComment", {{"item", item.id}, {"text", "µ \"" + name + "\"\nsecond line"}}},
        {"SetParameter",
         {{"name", "p" + std::to_string(round % 7)}, {"value", std::to_string(round) + " N"}}},
        {"SetValue",
         {{"item", "studies/" + std::to_string(round % 5) + ".yaml"}, {"value", kLift + "# " + name + "\n"}}},
        {"SetValue", {{"item", "studies/1.yaml"}, {"name", "steps[0].settings.steps"}, {"value", round}}},
        {"SetValue", {{"item", item.id}, {"name", "size"}, {"value", round}}},
        {"SetMaterial", {{"region", item.id}, {"material", "compact bone"}}},
        {"DeleteItem", {{"item", item.id}}},
        {"SetProjectSettings", {{"description", name}}}};
    static_cast<void>(project.session.execute(commands[one_of(random, commands.size())]));
}

}  // namespace

TEST_CASE("TST-CORE-104: undo everything, and do it all again", "[history]") {
    ProjectOfTest project;
    std::mt19937 random(104);
    std::vector<std::map<std::string, std::string>> states{all_texts(project.folder())};
    for (int round = 0; states.size() <= 200; ++round) {
        REQUIRE(round < 1000);
        edit(project, random, round);
        const auto lines = project.session.history().size();
        const auto now = all_texts(project.folder());
        if (lines == states.size()) {
            CHECK(now == states.back());  // refused, or nothing to change
        } else {
            states.push_back(now);
        }
    }
    CHECK(states.back().size() > 5);
    // Each step back and forth, and once more after opening the project again.
    for (std::size_t i = states.size() - 1; i > 0; --i) {
        project.run("Undo");
        REQUIRE(all_texts(project.folder()) == states[i - 1]);
        if (i == 100) {
            project.session.close();
            project.run("OpenProject", {{"path", project.folder().string()}});
            CHECK(project.warnings.empty());
        }
    }
    CHECK_FALSE(project.session.can_undo());
    project.run("Redo", {{"steps", 120}});
    CHECK(all_texts(project.folder()) == states[120]);
    project.run("Undo", {{"steps", 20}});
    CHECK(all_texts(project.folder()) == states[100]);
    project.run("Redo", {{"steps", 100}});
    CHECK(all_texts(project.folder()) == states[200]);
    CHECK_FALSE(project.session.can_redo());
}

TEST_CASE("undo works from another program", "[history]") {
    ProjectOfTest project;
    const auto before = all_texts(project.folder());
    project.put({{"name", "biceps"}});
    const auto after = all_texts(project.folder());
    project.session.close();
    Session other("command line");
    REQUIRE(other.open(project.folder()).ok());
    CHECK(other.can_undo());
    REQUIRE(other.undo().ok());
    CHECK(all_texts(project.folder()) == before);
    other.close();
    Session third("window");
    REQUIRE(third.open(project.folder()).ok());
    CHECK_FALSE(third.can_undo());
    REQUIRE(third.redo().ok());
    CHECK(all_texts(project.folder()) == after);
    const auto lines = third.history();
    REQUIRE(lines.size() == 2);
    CHECK(lines[0].command.name == "NewProject");
    CHECK(lines[1].source == "test");
    CHECK_FALSE(lines[1].undone);
}

TEST_CASE("the history shows what an action changed", "[history]") {
    ProjectOfTest project;
    project.write("studies/lift.yaml", kLift);
    project.run("SetValue", {{"item", "lift.steps[0].settings.steps"}, {"value", 9}});
    const auto lines = project.session.history();
    REQUIRE(lines.size() == 3);
    CHECK(lines[1].source == "another program");  // the study was written by hand
    CHECK_FALSE(lines[1].change.before.contains("studies/lift.yaml"));
    CHECK(lines[1].change.after.at("studies/lift.yaml") == kLift);
    CHECK(lines[2].change.before.at("studies/lift.yaml") == "    settings: {steps: 5}\n");
    CHECK(lines[2].change.after.at("studies/lift.yaml") == "    settings: {steps: 9}\n");
    CHECK(lines[2].command.inputs["value"] == 9);

    const auto shown = project.run("ShowHistory", {{"first", 3}});
    REQUIRE(shown["lines"].size() == 1);
    CHECK(shown["lines"][0]["files"]["studies/lift.yaml"]["after"] == "    settings: {steps: 9}\n");
    const auto difference = project.run("ShowHistory", {{"first", 1}, {"last", 3}, {"compare", true}});
    CHECK_FALSE(difference["files"]["studies/lift.yaml"].contains("before"));
    CHECK(project.refused("ShowHistory", {{"first", 9}, {"compare", true}}).code == "E-NOTFOUND");
}

TEST_CASE("texts of any kind come back from their differences", "[history]") {
    std::mt19937 random(5);
    const auto text = [&](std::size_t lines) {
        std::string result;
        for (std::size_t i = 0; i < lines; ++i)
            result += std::string(1, static_cast<char>('a' + one_of(random, 4))) + "\n";
        if (one_of(random, 3) == 0 && !result.empty()) result.pop_back();
        return result;
    };
    for (int round = 0; round < 3000; ++round) {
        const project::Texts a{{"x", text(one_of(random, 30))}}, b{{"x", text(one_of(random, 30))}};
        CAPTURE(a.at("x"), b.at("x"));
        const auto changes = compare(a, b);
        auto texts = a;
        REQUIRE(apply(changes, false, texts).ok());
        REQUIRE(texts == b);
        REQUIRE(apply(changes, true, texts).ok());
        REQUIRE(texts == a);
    }
    // One changed line of a long text is kept as one line.
    std::string lines;
    for (int i = 0; i < 5000; ++i) lines += "line " + std::to_string(i) + "\n";
    std::string other = lines;
    other.replace(other.find("line 70\n"), 8, "x\ny\n");
    other.replace(other.find("line 4000\n"), 10, "");
    const auto changes = compare({{"x", lines}}, {{"x", other}});
    REQUIRE(changes.at("x").hunks.size() == 2);
    CHECK(changes.at("x").hunks[0].before == "line 70\n");
    // Texts with nothing in common are still kept whole.
    std::string numbers;
    for (int i = 0; i < 3000; ++i) numbers += std::to_string(i) + "\n";
    project::Texts texts{{"x", lines}};
    REQUIRE(apply(compare(texts, {{"x", numbers}}), false, texts).ok());
    CHECK(texts.at("x") == numbers);
    CHECK(apply(changes, false, texts).problem().code == "E-CONFIG");
}

TEST_CASE("revert goes back to the last save, and can be undone", "[history]") {
    ProjectOfTest project;
    project.put({{"name", "a"}});
    project.run("SaveProject");
    const auto saved = all_texts(project.folder());
    project.put({{"name", "b"}});
    project.run("Undo", {{"steps", 2}});
    project.put({{"name", "c"}});
    const auto later = all_texts(project.folder());
    CHECK(project.run("RevertProject")["changed"] == true);
    CHECK(all_texts(project.folder()) == saved);
    project.run("Undo");
    CHECK(all_texts(project.folder()) == later);
    project.run("Redo");
    CHECK(project.run("RevertProject")["changed"] == false);
    CHECK(project.warnings.size() == 1);
}

// Part of TST-CORE-110: the script gives the same text. Its results need the engine.
TEST_CASE("part of TST-CORE-110: the history is a script", "[history]") {
    ProjectOfTest project;
    project.put({{"name", "biceps"}, {"settings", {{"on", true}, {"none", nullptr}}}});
    project.run("RenameItem", {{"item", "biceps"}, {"name", "left \"arm\""}});
    project.run("SaveProject");
    project.run("TagItem", {{"item", "part-1"}, {"tags", "x"}});
    project.run("Undo");
    project.run("SetProjectSettings", {{"author", "someone"}});
    project.run("RevertProject");
    project.run("SetProjectSettings", {{"licence", "CC BY 4.0"}});
    const auto script = project.run("ShowHistory", {{"as_python", true}})["python"].get<std::string>();
    const auto calls = script.substr(script.find("session.execute"));
    CHECK(calls ==
          "session.execute(\"NewProject\", {\"path\": sys.argv[1], \"name\": \"arm\"})\n"
          "session.execute(\"PutItem\", {\"fields\": {\"name\": \"biceps\", \"settings\": {\"on\": True, "
          "\"none\": None}}})\n"
          "session.execute(\"RenameItem\", {\"item\": \"part-1\", \"name\": \"left \\\"arm\\\"\"})\n"
          "session.execute(\"SetProjectSettings\", {\"licence\": \"CC BY 4.0\"})\n");
}

TEST_CASE("a file that was changed outside is taken in, and this can be undone", "[history]") {
    ProjectOfTest project;
    project.write("studies/lift.yaml", kLift);
    CHECK(project.run("ShowInfo")["items"][0]["name"] == "lift");
    CHECK_THAT(project.warnings.at(0).text, ContainsSubstring("studies/lift.yaml was changed outside"));
    const auto [open, how] = GENERATE(table<bool, std::string>({{true, "change"},
                                                                {false, "change"},
                                                                {true, "remove"},
                                                                {false, "remove"},
                                                                {true, "older"},
                                                                {false, "older"}}));
    CAPTURE(open, how);
    const auto edited = kLift + "resources: {cores: 2}\n";
    if (how == "older") project.run("SetValue", {{"item", "lift.steps[0].settings.steps"}, {"value", 9}});
    const auto before = all_texts(project.folder());
    if (!open) project.session.close();
    if (how == "remove") std::filesystem::remove(project.folder() / "studies/lift.yaml");
    if (how == "change") project.write("studies/lift.yaml", edited);
    if (how == "older") project.write("studies/lift.yaml", kLift);  // as Git does
    if (!open) project.run("OpenProject", {{"path", project.folder().string()}});
    if (open) project.run("ShowInfo");
    CHECK(project.warnings.size() == 1);
    CHECK(project.file("studies/lift.yaml") == (how == "remove"   ? "(no file)"
                                                : how == "change" ? edited
                                                                  : kLift));
    CHECK(project.session.items().size() == (how == "remove" ? 0 : 1));
    project.run("Undo");
    CHECK(all_texts(project.folder()) == before);
}

TEST_CASE("the project file may be written by hand", "[history]") {
    ProjectOfTest project;
    project.session.close();
    const std::string by_hand =
        "# my project\nname: arm   # short\nformat: 1\nitems:\n# the first\n- id: part-1\n  kind: part\n  "
        "name: biceps\n"
        "  special: {x: 1}   # of a tool we do not know\n- {id: part-7, kind: gripper, name: hand, force: 5 "
        "N}\n"
        "# the end\nauthor: me\nfuture: [1, 2]\n";
    project.write("project.yaml", by_hand);
    project.run("OpenProject", {{"path", project.folder().string()}});
    CHECK(project.item("hand").kind == "gripper");
    project.run("SetProjectSettings", {{"author", "you"}});
    project.run("RenameItem", {{"item", "hand"}, {"name", "left hand"}});
    const auto text = project.file("project.yaml");
    CHECK_THAT(text, ContainsSubstring("# my project\nname: arm   # short\n"));
    CHECK_THAT(text, ContainsSubstring("  special: {x: 1}   # of a tool we do not know\n"));
    CHECK_THAT(text, ContainsSubstring("name: left hand\n  force: 5 N\n"));
    CHECK_THAT(text, ContainsSubstring("author: you\nfuture: [1, 2]\n"));
    project.run("TagItem", {{"item", "biceps"}, {"tags", "x"}});
    CHECK_THAT(project.file("project.yaml"), ContainsSubstring("  tags: [x]\n  special: {x: 1}\n"));
}

TEST_CASE("changes stay in memory when the user saves on request", "[history]") {
    ProjectOfTest project;
    project.run("UserSettings", {{"name", "saving.mode"}, {"value", "on_request"}});
    project.write("studies/lift.yaml", kLift);
    const auto before = all_texts(project.folder());
    project.run("SetValue", {{"item", "lift.steps[0].settings.steps"}, {"value", 9}});
    project.put({{"name", "biceps"}});
    CHECK(all_texts(project.folder()) == before);
    CHECK_THAT(project.session.text("studies/lift.yaml").value(), ContainsSubstring("steps: 9"));
    CHECK(project.run("ShowInfo")["saved"] == false);

    SECTION("saved") {
        project.run("SaveProject");
        CHECK_THAT(project.file("studies/lift.yaml"), ContainsSubstring("steps: 9"));
        CHECK_THAT(project.file("project.yaml"), ContainsSubstring("biceps"));
    }
    SECTION("found again after the program ended") {
        project.session.close();
        project.run("OpenProject", {{"path", project.folder().string()}});
        CHECK_THAT(project.warnings.at(0).text, ContainsSubstring("Unsaved work was found: 3 changes"));
        CHECK(project.item("biceps").id == "part-1");
        CHECK(all_texts(project.folder()) == before);
        project.run("Undo", {{"steps", 2}});
        CHECK(project.session.text("studies/lift.yaml").value() == kLift);
        project.run("Redo", {{"steps", 2}});
        project.run("SaveProject");
        CHECK_THAT(project.file("project.yaml"), ContainsSubstring("biceps"));
    }
}
