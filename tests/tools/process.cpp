#include "engine/process/process.hpp"

#include <unistd.h>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <fstream>
#include <thread>

#include "core/files/atomic_write.hpp"
#include "core/files/scratch.hpp"
#include "tests/tool_folder.hpp"

namespace fs = std::filesystem;
using namespace matrix;
using namespace std::chrono_literals;
using Catch::Matchers::ContainsSubstring;

namespace {

/// Exit code of a shell script. Its messages go to log.txt.
int run_script(const fs::path& folder, const std::string& script,
               const std::vector<std::string>& extra = {}) {
    const auto result =
        engine::run_program({"/bin/sh", "-c", script}, folder, folder / "log.txt", 30s, extra);
    REQUIRE(result.ok());
    return result.value().exit_code;
}

std::string log_of(const fs::path& folder) { return files::read_all(folder / "log.txt").value(); }

/// An ended process may stay listed as Z until its parent looks at it.
bool alive(const std::string& process) {
    std::ifstream file("/proc/" + process + "/stat");
    std::string number, name, state;
    return file >> number >> name >> state && state != "Z" && state != "X";
}

}  // namespace

TEST_CASE("a program gives back its exit code, messages, and time", "[process]") {
    const files::ScratchFolder folder;
    const auto& here = folder.path();
    CHECK(run_script(here, "exit 0") == 0);
    CHECK(run_script(here, "exit 7") == 7);
    CHECK(run_script(here, "kill -SEGV $$") == 128 + 11);

    run_script(here, "echo to screen; echo to errors >&2; pwd");
    CHECK_THAT(log_of(here), ContainsSubstring("to screen") && ContainsSubstring("to errors") &&
                                 ContainsSubstring(here.filename().string()));
    run_script(here, "echo short");
    CHECK(log_of(here) == "short\n");  // the log starts empty each time

    CHECK(run_script(here, "read answer") != 0);  // nobody can type, so a question ends at once
    const auto slow = engine::run_program({"/bin/sleep", "0.3"}, here, here / "log.txt", 30s);
    REQUIRE(slow.ok());
    CHECK(slow.value().seconds >= 0.3);
}

TEST_CASE("extra settings of the environment win over the old ones", "[process]") {
    const files::ScratchFolder folder;
    ::setenv("MATRIX_TEST_VALUE", "old", 1);
    run_script(folder.path(), "echo $MATRIX_TEST_VALUE $OMP_NUM_THREADS",
               {"MATRIX_TEST_VALUE=new", "OMP_NUM_THREADS=2"});
    CHECK(log_of(folder.path()) == "new 2\n");
    ::unsetenv("MATRIX_TEST_VALUE");
}

TEST_CASE("the time limit ends the program and all it started", "[process]") {
    const files::ScratchFolder folder;
    const auto start = std::chrono::steady_clock::now();
    const auto result = engine::run_program(
        {"/bin/sh", "-c",
         "sleep 300 & echo $! > child; (sleep 300 & echo $! > grandchild; wait) & echo $$ > parent; wait"},
        folder.path(), folder.path() / "log.txt", 1s);
    CHECK(std::chrono::steady_clock::now() - start < 10s);
    REQUIRE_FALSE(result.ok());
    CHECK(result.problem().code == "E-TOOL");
    CHECK_THAT(result.problem().text, ContainsSubstring("1 s"));
    for (const auto* name : {"parent", "child", "grandchild"}) {
        std::string process;
        REQUIRE(std::ifstream(folder.path() / name) >> process);
        for (int i = 0; i < 100 && alive(process); ++i) std::this_thread::sleep_for(20ms);
        CHECK_FALSE(alive(process));
    }
}

TEST_CASE("a name with spaces and shell characters stays a name", "[process]") {
    const files::ScratchFolder folder;
    const auto inner = folder.path() / "my study; touch stolen";
    fs::create_directory(inner);
    const std::string name = "a b; touch stolen & $(touch stolen) `touch stolen` | > stolen '\" *.stl";
    REQUIRE(files::write_safely(inner / name, "content").ok());
    const auto result = engine::run_program({"/bin/cat", name}, inner, inner / "log $(x).txt", 30s);
    REQUIRE(result.ok());
    CHECK(result.value().exit_code == 0);
    CHECK(files::read_all(inner / "log $(x).txt").value() == "content");
    CHECK_FALSE(fs::exists(inner / "stolen"));
    CHECK_FALSE(fs::exists(folder.path() / "stolen"));
    CHECK(std::distance(fs::directory_iterator(inner), fs::directory_iterator()) == 2);
}

TEST_CASE("a program that cannot start is named", "[process]") {
    const files::ScratchFolder folder;
    const auto text = folder.path() / "not a program";
    REQUIRE(files::write_safely(text, "hello").ok());
    for (const auto& path : {fs::path("/no/such/solver"), text}) {
        const auto result =
            engine::run_program({path.string()}, folder.path(), folder.path() / "log.txt", 5s);
        REQUIRE_FALSE(result.ok());
        CHECK(result.problem().code == "E-TOOL");
        CHECK_THAT(result.problem().text, ContainsSubstring(path.string()));
    }
}

TEST_CASE("tools are found in MATRIX_TOOLS by full path, and never in the current folder", "[process]") {
    const files::ScratchFolder folder;
    const auto program = folder.path() / "tools" / "stand-in" / "bin" / "run me";
    fs::create_directories(program.parent_path());
    REQUIRE(files::write_safely(program, "#!/bin/sh\nexit 5\n").ok());

    const auto before = fs::current_path();
    fs::current_path(folder.path());
    {
        const tests::ToolFolder set("tools");  // not a full path
        CHECK(engine::find_tool("stand-in", "run me").problem().code ==
              "E-MISSING");  // not allowed to run yet
        fs::permissions(program, fs::perms::owner_all);
        const auto found = engine::find_tool("stand-in", "run me");
        REQUIRE(found.ok());
        CHECK(found.value().is_absolute());
        const auto result = engine::run_program({found.value().string()}, "/", folder.path() / "log.txt", 5s);
        REQUIRE(result.ok());
        CHECK(result.value().exit_code == 5);
    }
    {
        const tests::ToolFolder set("");  // set but empty
        CHECK(engine::find_tool("stand-in", "run me").problem().code == "E-MISSING");
    }
    // A folder from someone else could bring programs. Neither it nor a folder below it may start them.
    fs::rename("tools", ".tools");
    fs::create_directories("deep/down");
    for (const auto* place : {".", "deep/down"}) {
        fs::current_path(folder.path() / place);
        const tests::ToolFolder set("");
        CHECK(engine::find_tool("stand-in", "run me").problem().code == "E-MISSING");
    }
    fs::current_path(before);
    {
        const tests::ToolFolder set(folder.path() / "empty");  // no looking elsewhere
        CHECK(engine::find_tool("ftetwild", "FloatTetwild_bin").problem().code == "E-MISSING");
    }
}

TEST_CASE("a time limit may be part of a second or very long", "[process]") {
    const files::ScratchFolder folder;
    const auto log = folder.path() / "log.txt";
    const auto start = std::chrono::steady_clock::now();
    const auto stopped = engine::run_program({"/bin/sleep", "30"}, folder.path(), log, 0.4s);
    CHECK(std::chrono::steady_clock::now() - start < 5s);
    REQUIRE_FALSE(stopped.ok());
    CHECK_THAT(stopped.problem().text, ContainsSubstring("after 0.4 s"));
    CHECK(engine::run_program({"/bin/sleep", "0.1"}, folder.path(), log, engine::Seconds(1e300)).ok());
}
