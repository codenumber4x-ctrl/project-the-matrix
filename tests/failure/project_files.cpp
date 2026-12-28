// What happens to a project when something breaks
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <csignal>
#include <fstream>
#include <random>
#include <thread>

#include "core/commands/history.hpp"
#include "core/files/lock.hpp"
#include "core/project/project_io.hpp"
#include "tests/project_of_test.hpp"

using namespace matrix;
using namespace matrix::tests;
using Catch::Matchers::ContainsSubstring;
namespace fs = std::filesystem;

TEST_CASE("TST-CORE-103: a program stopped while it saves leaves the old or the new project", "[project]") {
    ProjectOfTest project;
    project.put({{"name", "part 0"}, {"settings", {{"size", 0}}}});
    project.write("studies/lift.yaml", kLift);
    project.run("ShowInfo");
    const auto prepared = project.session.history().back().number;
    project.session.close();
    const auto manual = GENERATE(false, true);
    if (manual) project.run("UserSettings", {{"name", "saving.mode"}, {"value", "on_request"}});

    std::mt19937 random(103);
    std::uniform_int_distribution wait_us(2'000, 25'000);
    std::size_t finished_later = 0, most = 0;
    for (int round = 0; round < 100; ++round) {
        int ready[2];
        REQUIRE(::pipe(ready) == 0);
        const pid_t child = ::fork();
        REQUIRE(child >= 0);
        if (child == 0) {
            // Each step changes two files: the number in both must always be the same.
            Session session("child");
            if (!session.open(project.folder())) ::_exit(1);
            if (::write(ready[1], "x", 1) != 1) ::_exit(4);
            for (int n = 1;; ++n) {
                const auto text = kLift + "number: " + std::to_string(n) + "\n";
                if (n % 5 == 4 && session.undo(1)) continue;
                if (n % 5 == 0 && manual && !session.execute({"SaveProject", {}})) ::_exit(3);
                const Json fields = {{"id", "part-1"}, {"name", "part " + std::to_string(n)}};
                if (!session.execute({"PutItem", {{"fields", fields}}})) ::_exit(2);
                if (!session.execute({"SetValue", {{"item", "studies/lift.yaml"}, {"value", text}}}))
                    ::_exit(2);
                if (!session.execute({"RenameItem", {{"item", "lift"}, {"name", "lift"}}})) ::_exit(2);
            }
        }
        ::close(ready[1]);
        // In every fourth round it may also be stopped while it still opens the project.
        char byte = 0;
        if (round % 4 != 0) REQUIRE(::read(ready[0], &byte, 1) == 1);
        ::close(ready[0]);
        std::this_thread::sleep_for(std::chrono::microseconds(wait_us(random)));
        ::kill(child, SIGKILL);
        int status = 0;
        REQUIRE(::waitpid(child, &status, 0) == child);
        CAPTURE(round, WIFEXITED(status) ? WEXITSTATUS(status) : -1);
        REQUIRE(WIFSIGNALED(status));

        const auto on_disk = all_texts(project.folder());
        auto opened = project.session.execute({"OpenProject", {{"path", project.folder().string()}}});
        CAPTURE(opened ? "" : opened.problem().text);
        REQUIRE(opened.ok());
        for (const auto& note : opened.value().warnings) {
            CAPTURE(note.text);
            // Never a change from outside, and never a damaged history: it is all our own work.
            REQUIRE(note.text.starts_with("Unsaved work was found"));
        }
        if (!manual && all_texts(project.folder()) != on_disk) ++finished_later;
        REQUIRE(project.session.items().size() == 2);
        REQUIRE(project.session.find("lift").ok());
        most = std::max(most, project.session.history().size());
        // Undo still knows every step. The preparation stays, because each round needs it.
        const auto lines = project.session.history();
        const auto last = std::ranges::find(lines.rbegin(), lines.rend(), false, &HistoryLine::undone);
        if (last != lines.rend() && last->number > prepared) REQUIRE(project.session.undo().ok());
        project.session.close();
    }
    CAPTURE(finished_later, most);
    CHECK(most > 100);  // saves did happen
}

TEST_CASE("a change that was in the history but not in the files is finished", "[project]") {
    ProjectOfTest project;
    project.write("studies/lift.yaml", kLift);
    project.run("ShowInfo");
    const auto before = all_texts(project.folder());
    project.run("RenameItem", {{"item", "lift"}, {"name", "raise"}});
    const auto after = all_texts(project.folder());
    project.session.close();
    // As if the power went after one of three files
    fs::remove(project.folder() / "studies/raise.yaml");
    project.write("studies/lift.yaml", before.at("studies/lift.yaml"));
    std::ofstream(project.folder() / ".lock") << "a program that died";
    project.run("OpenProject", {{"path", project.folder().string()}});
    CHECK(project.warnings.empty());
    CHECK(all_texts(project.folder()) == after);
    project.run("Undo");
    CHECK(all_texts(project.folder()) == before);
}

TEST_CASE("a second program is told who has the project", "[project]") {
    ProjectOfTest project;
    Session other("window");
    const auto refused = other.open(project.folder());
    REQUIRE_FALSE(refused.ok());
    CHECK(refused.problem().code == "E-LOCKED");
    CHECK_THAT(refused.problem().text,
               ContainsSubstring("is open in test (process " + std::to_string(::getpid())));
    CHECK_FALSE(other.is_open());
    project.session.close();
    CHECK_FALSE(fs::exists(project.folder() / ".lock"));
    CHECK(other.open(project.folder()).ok());
}

TEST_CASE("a lock of a program that died is taken over", "[project]") {
    ProjectOfTest project;
    project.session.close();
    const pid_t child = ::fork();
    REQUIRE(child >= 0);
    if (child == 0) {
        Session session("child");
        ::_exit(session.open(project.folder()) ? 0 : 1);  // without closing
    }
    int status = 0;
    REQUIRE(::waitpid(child, &status, 0) == child);
    REQUIRE((WIFEXITED(status) && WEXITSTATUS(status) == 0));
    CHECK(fs::exists(project.folder() / ".lock"));
    CHECK(project.session.open(project.folder()).ok());
}

TEST_CASE("a damaged project file names its line, and an automatic save helps", "[project]") {
    ProjectOfTest project;
    project.put({{"name", "biceps"}});
    // The first copy is made at once, and the next only after some minutes.
    const auto saves = project::list_autosaves(project.folder());
    REQUIRE(saves.size() == 1);
    const auto good = files::read_all(saves[0].folder / "project.yaml").value();
    CHECK(project.file("project.yaml") == good);
    project.session.close();
    const auto [text, words] = GENERATE(table<std::string, std::string>(
        {{"format: 1\nname: [arm\n", "line 3"},
         {"format: 1\nitems:\n  - {name: x}\n", "item 1 has no id"},
         {"format: 1\nitems:\n  - {id: a-1, kind: a}\n  - {id: a-1, kind: a}\n", "two items have the id a-1"},
         {"format: 1\nitems: 5\n", "items is not a list"},
         {"", "does not hold a project"},
         {"format: 1\nname: \xff\n", "UTF-8"}}));
    project.write("project.yaml", text);
    const auto problem = project.refused("OpenProject", {{"path", project.folder().string()}});
    CHECK(problem.code == "E-FORMAT");
    CHECK_THAT(problem.text, ContainsSubstring(words));
    CHECK(project.refused("OpenProject", {{"path", project.folder().string()}, {"autosave", "1999"}}).code ==
          "E-NOTFOUND");
    project.run("OpenProject", {{"path", project.folder().string()}, {"autosave", "latest"}});
    CHECK(project.file("project.yaml") == good);
    CHECK(project.item("biceps").id == "part-1");
    CHECK(project.file("project.yaml.before") == text);
}

TEST_CASE("a damaged history does not stop the project", "[project]") {
    ProjectOfTest project;
    project.put({{"name", "biceps"}});
    project.session.close();
    const auto before = all_texts(project.folder());
    std::string lines = project.file("history.jsonl");
    const auto how = GENERATE(as<std::string>(), "cut", "damaged", "gone", "false");
    CAPTURE(how);
    if (how == "cut") lines += "{\"number\":3,\"time\":\"20";
    if (how == "damaged") lines[lines.find('\n') / 2] = '\0';
    if (how == "false") lines.replace(lines.find("biceps"), 6, "triceps");
    if (how == "gone") {
        fs::remove(project.folder() / "history.jsonl");
    } else {
        project.write("history.jsonl", lines);
    }
    project.run("OpenProject", {{"path", project.folder().string()}});
    CHECK(project.item("biceps").id == "part-1");
    CHECK(all_texts(project.folder()) == before);
    CHECK(project.session.can_undo() == (how == "cut" || how == "false"));
    project.put({{"name", "femur"}});
    project.run("Undo");
    CHECK(all_texts(project.folder()) == before);
    project.session.close();
    project.run("OpenProject", {{"path", project.folder().string()}});
    CHECK(project.warnings.empty());
}

TEST_CASE("a full disk refuses the change and keeps the project", "[project]") {
    ProjectOfTest project;
    project.put({{"name", "biceps"}});
    const auto before = all_texts(project.folder());
    const auto history = project.file("history.jsonl");
    rlimit old{};
    ::getrlimit(RLIMIT_FSIZE, &old);
    ::signal(SIGXFSZ, SIG_IGN);
    const rlimit small{history.size() + 100, old.rlim_max};
    ::setrlimit(RLIMIT_FSIZE, &small);
    const auto result =
        project.session.execute({"TagItem", {{"item", "biceps"}, {"tags", {std::string(500, 'x')}}}});
    ::setrlimit(RLIMIT_FSIZE, &old);
    ::signal(SIGXFSZ, SIG_DFL);
    REQUIRE_FALSE(result.ok());
    CHECK(result.problem().code == "E-DISK");
    CHECK(all_texts(project.folder()) == before);
    CHECK(project.file("history.jsonl") == history);
    CHECK(project.item("biceps").tags.empty());
    project.run("TagItem", {{"item", "biceps"}, {"tags", "x"}});
    project.run("Undo");
    CHECK(all_texts(project.folder()) == before);
}

// Part of TST-CORE-106: there is only one format so far, and the project files without a number before it.
TEST_CASE("part of TST-CORE-106: old projects are upgraded in a copy, and newer ones are read only",
          "[project]") {
    ProjectOfTest project;
    project.put({{"name", "biceps"}});
    project.write("geometry/note.txt", "an original");
    project.session.close();
    fs::remove(project.folder() / "history.jsonl");
    std::string text = project.file("project.yaml");
    text.erase(0, std::string("format: 1\n").size());
    project.write("project.yaml", text);
    const auto old = all_texts(project.folder());
    project.run("OpenProject", {{"path", project.folder().string()}});
    CHECK(project.warnings.at(0).code == "E-VERSION");
    CHECK(project.session.folder().filename() == "arm-format1.matrix");
    CHECK(project.session.settings()["format"] == 1);
    CHECK(fs::exists(project.session.folder() / "geometry/note.txt"));
    CHECK(project.item("biceps").id == "part-1");
    CHECK(all_texts(project.folder()) == old);
    project.session.close();

    project.write("project.yaml", "format: 2\nnew: {field: 1}\n" + text);
    const auto newer = all_texts(project.folder());
    const auto opened = project.run("OpenProject", {{"path", project.folder().string()}});
    CHECK(opened["read_only"] == true);
    CHECK(project.item("biceps").id == "part-1");
    CHECK(project.refused("TagItem", {{"item", "biceps"}, {"tags", "x"}}).code == "E-VERSION");
    CHECK(project.refused("SaveProject").code == "E-VERSION");
    CHECK(project.refused("Undo").code == "E-VERSION");
    CHECK(all_texts(project.folder()) == newer);
    CHECK_FALSE(fs::exists(project.folder() / "history.jsonl"));
}

TEST_CASE("a study that cannot be read is marked with its line", "[project]") {
    ProjectOfTest project;
    project.write("studies/lift.yaml", kLift + "bad: [1\n");
    project.run("ShowInfo");
    CHECK(project.item("lift").state == "failed");
    const auto problems = project.session.problems();
    REQUIRE(problems.size() == 1);
    CHECK(problems[0].code == "E-CONFIG");
    CHECK_THAT(problems[0].text, ContainsSubstring("studies/lift.yaml, line 12"));
    CHECK(project.refused("SetValue", {{"item", "lift.study"}, {"value", "x"}}).code == "E-CONFIG");
    project.write("studies/lift.yaml", kLift);
    project.run("ShowInfo");
    CHECK(project.session.problems().empty());
}
