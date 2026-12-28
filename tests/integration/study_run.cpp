// A study is run inside this program, without the engine and without Python.
#include <catch2/catch_approx.hpp>
#include <fstream>

#include "adapters/commands/file_commands.hpp"
#include "core/files/scratch.hpp"
#include "core/geometry/mesh/select.hpp"
#include "core/geometry/mesh/store.hpp"
#include "engine/jobs/solver_messages.hpp"
#include "engine/study/study.hpp"
#include "engine/study/summary.hpp"
#include "tests/engine_folder.hpp"
#include "tests/mesh_of.hpp"

namespace fs = std::filesystem;
using namespace matrix;
using Catch::Approx;

namespace {

const fs::path kFemurStudy = fs::path(MATRIX_SOURCE_FOLDER) / "examples/femur-stance.yaml";

}  // namespace

TEST_CASE("forces that do not balance are noticed", "[engine][febio][ftetwild]") {
    commands::add_file_tools();
    ::setenv("MATRIX_ANATOMY", tests::anatomy_folder().c_str(), 1);
    const files::ScratchFolder place;
    const auto mesh = place.path() / "femur.msh";
    REQUIRE(geometry::write_msh(mesh, tests::mesh_of(tests::body_part("FJ3365"), 20.0, 2.0)).ok());

    std::vector<validation::Mistake> mistakes;
    auto prepared =
        engine::prepare({.study = kFemurStudy, .folder = place.path() / "out", .mesh = mesh}, mistakes);
    REQUIRE(prepared.ok());
    const auto study = prepared.value().reading.study;
    const auto run = engine::run_study(std::move(prepared.value()), [](auto&&...) {}, false);
    REQUIRE(run.ok());

    const auto& [points, tets, regions_of_file, middles] = run.value().mesh;
    const auto axis = run.value().summary["long_axis"].get<std::array<double, 3>>();
    results::Regions regions;
    for (const auto& [name, shares] : study.regions) {
        regions[name] = geometry::select_along(points, {axis}, shares[0], shares[1]);
    }
    const auto& solved = run.value().solved;
    const auto balance = [&](const auto& move_m, const auto& reaction_N) {
        return results::force_balance(study, regions, points, move_m, reaction_N, solved.rounding_N);
    };
    CHECK(balance(solved.move_m, solved.reaction_N).passed == true);

    auto too_much = solved.reaction_N;
    for (auto& force : too_much) force = 1.001 * force;
    const auto more = balance(solved.move_m, too_much);
    CHECK(more.passed == false);
    CHECK(more.force_left_over.value() == Approx(1e-3).epsilon(1e-3));

    auto aside = solved.move_m;  // the same forces, but 1 mm out of line
    for (const auto point : regions.at("knee")) aside[static_cast<std::size_t>(point)][0] += 1e-3;
    const auto out_of_line = balance(aside, solved.reaction_N);
    CHECK(out_of_line.passed == false);
    CHECK(out_of_line.force_left_over.value() < 1e-6);
}

TEST_CASE("von Mises stress of known stresses", "[engine]") {
    // Pulling one way gives the pull. Pressure from all sides gives nothing. Shear gives sqrt(3) times
    // itself.
    const auto found = engine::von_mises(
        {{5, 0, 0, 0, 0, 0}, {-7, -7, -7, 0, 0, 0}, {0, 0, 0, 2, 0, 0}, {0, 0, 0, 0, 2, 0}});
    REQUIRE(found.size() == 4);
    CHECK(found[0] == Approx(5.0).epsilon(1e-6));
    CHECK(found[1] == Approx(0.0).margin(1e-12));
    CHECK(found[2] == Approx(2.0 * std::sqrt(3.0)).epsilon(1e-6));
    CHECK(found[3] == Approx(2.0 * std::sqrt(3.0)).epsilon(1e-6));
}

TEST_CASE("the messages of a solver are passed on once, without titles, and with its time", "[engine]") {
    CHECK(engine::without_titles("a\x1b]0;(10%) model\x07"
                                 "b\x1b]c") == "ab\x1b]c");
    CHECK_FALSE(engine::time_reached("converged at time : ").has_value());
    CHECK(engine::time_reached("converged at time : 0.2\nconverged at time : 4e-1\nmore") == 0.4);

    const files::ScratchFolder place;
    const auto file = place.path() / "messages.txt";
    std::string told;
    double last = 0.0;
    engine::SolverMessages messages(file,
                                    [&](const std::string& step, double share, const std::string& text) {
                                        CHECK(step == "solve");
                                        told += text + "|";
                                        last = share;
                                    });
    messages.pass_on();  // there is no file yet
    std::ofstream log(file, std::ios::binary);
    log << "\nfirst\n" << std::flush;
    messages.pass_on();
    log << "converged at time : 0.5\n" << std::flush;
    messages.pass_on();
    messages.pass_on();
    CHECK(told == "first|converged at time : 0.5|");
    CHECK(last == 0.5);
}

TEST_CASE("the engine and its worker need no Python", "[engine][febio][ftetwild]") {
    const tests::EngineFolder engine;
    ::setenv("MATRIX_ANATOMY", tests::anatomy_folder().c_str(), 1);
    const auto place = files::ScratchFolder();
    const auto before = fs::path(std::getenv("PATH"));
    ::setenv("PATH", "/nowhere", 1);
    const auto run =
        links::start_run({.study = kFemurStudy, .folder = place.path() / "out", .allow_holes = true});
    ::setenv("PATH", before.c_str(), 1);
    REQUIRE(run.ok());
    std::size_t looked_at = 0;
    for (const auto& process : fs::directory_iterator("/proc")) {
        std::error_code ignored;
        const auto program = fs::read_symlink(process.path() / "exe", ignored).filename();
        const auto loaded = files::read_all(process.path() / "maps");
        if (program != "matrix-engine" || !loaded) continue;
        ++looked_at;
        CHECK(loaded.value().find("python3") == std::string::npos);
    }
    CHECK(looked_at >= 2);
    CHECK(links::stop_run(place.path() / "out").value().state == "stopped");
}
