#include <catch2/matchers/catch_matchers_string.hpp>

#include "adapters/ftetwild/run.hpp"
#include "core/files/scratch.hpp"
#include "tests/anatomy.hpp"
#include "tests/tool_folder.hpp"

namespace fs = std::filesystem;
using namespace matrix;

namespace {

/// Runs the adapter against a small script that stands in for fTetWild and misbehaves.
Outcome<geometry::Mesh> mesh_with(const std::string& script) {
    const files::ScratchFolder tools;
    const auto program = tools.path() / "ftetwild" / "bin" / "FloatTetwild_bin";
    fs::create_directories(program.parent_path());
    REQUIRE(files::write_safely(program, "#!/bin/sh\n" + script).ok());
    fs::permissions(program, fs::perms::owner_all);
    const tests::ToolFolder set(tools.path());
    return ftetwild::mesh(tests::body_part("FJ3387"),
                          {.size_m = 0.01, .max_move_m = 0.001, .limit = std::chrono::seconds(1)});
}

}  // namespace

// Part of TST-CORE-105: the tool and its install command are named. Projects do not exist yet.
TEST_CASE("part of TST-CORE-105: a missing tool is named with its install command", "[process]") {
    const files::ScratchFolder empty;
    const tests::ToolFolder set(empty.path());
    const auto before = fs::current_path();
    fs::current_path(empty.path());  // away from the project, whose .tools folder would be found
    const auto result = ftetwild::mesh(tests::body_part("FJ3387"), {.size_m = 0.01, .max_move_m = 0.001});
    fs::current_path(before);
    REQUIRE_FALSE(result.ok());
    CHECK(result.problem().code == "E-MISSING");
    CHECK_THAT(result.problem().text, Catch::Matchers::ContainsSubstring("ftetwild"));
    CHECK_THAT(result.problem().fix, Catch::Matchers::ContainsSubstring("pixi run -e tools ftetwild"));
}

TEST_CASE("a mesher that misbehaves gives a clear answer", "[process]") {
    CHECK(mesh_with("exit 3").problem().code == "E-MESH");
    CHECK(mesh_with("kill -SEGV $$").problem().code == "E-MESH");
    CHECK(mesh_with("sleep 60").problem().code == "E-TOOL");
    CHECK(mesh_with("exit 0").problem().code == "E-READ");  // no mesh was written
    CHECK(mesh_with("echo nonsense > out.msh").problem().code == "E-READ");
}

TEST_CASE("wishes that make no sense are refused before the mesher runs", "[process]") {
    const files::ScratchFolder tools;
    const auto program = tools.path() / "ftetwild" / "bin" / "FloatTetwild_bin";
    fs::create_directories(program.parent_path());
    fs::copy_file("/bin/false", program);
    const tests::ToolFolder set(tools.path());
    const auto bone = tests::body_part("FJ3387");
    const double nan = std::nan("");
    CHECK(ftetwild::mesh(bone, {}).problem().code == "E-INPUT");
    CHECK(ftetwild::mesh(bone, {.size_m = 0.01, .max_move_m = 0.0}).problem().code == "E-INPUT");
    CHECK(ftetwild::mesh(bone, {.size_m = nan, .max_move_m = 0.001}).problem().code == "E-INPUT");
    CHECK(ftetwild::mesh({}, {.size_m = 0.01, .max_move_m = 0.001}).problem().code == "E-SHAPE");
}
