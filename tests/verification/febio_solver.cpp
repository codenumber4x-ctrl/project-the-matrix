// FEBio against exact answers and physical laws, on real bones and muscles.
// Shapes: BodyParts3D, (c) The Database Center for Life Science, CC BY 4.0. Read from the anatomy folder,
// never stored here.
#include <catch2/generators/catch_generators.hpp>
#include <format>
#include <limits>
#include <numbers>
#include <random>

#include "core/files/atomic_write.hpp"
#include "core/geometry/mesh/fibres.hpp"
#include "core/geometry/mesh/refine.hpp"
#include "tests/tool_folder.hpp"
#include "tests/verification/febio_cases.hpp"

namespace {

namespace fs = std::filesystem;
using namespace matrix;
using namespace matrix::tests;

/// Code of the problem, or "none".
std::string code_of(const febio::Model& model) {
    const auto text = febio::write_feb(model);
    return text ? "none" : text.problem().code;
}

/// Pulled to 1.5 times its length along `a`, with the sides free: they shrink until no stress is left there,
/// which is where mu (s^2 - 1) + lambda ln(1.5 s^2) = 0. Solved by halving.
Matrix3 pulled(const Point& a, const febio::Material& m) {
    const double mu = 1.0 / (2.0 * (1.0 + m.poisson_ratio));
    const double lambda = m.poisson_ratio / ((1.0 + m.poisson_ratio) * (1.0 - 2.0 * m.poisson_ratio));
    double low = 0.5, high = 1.0;
    for (int i = 0; i < 60; ++i) {
        const double s = 0.5 * (low + high);
        (mu * (s * s - 1.0) + lambda * std::log(1.5 * s * s) > 0.0 ? high : low) = s;
    }
    Matrix3 F{};
    for (std::size_t i = 0; i < 3; ++i) {
        for (std::size_t j = 0; j < 3; ++j) F[i][j] = (i == j ? low : 0.0) + (1.5 - low) * a[i] * a[j];
    }
    return F;
}

}  // namespace

TEST_CASE("TST-MUS-101 a femur stretched to 1.5 times its length", "[febio][verification]") {
    const auto& mesh = coarse_femur();
    const Point along = geometry::long_axis(mesh.points);
    const auto results = solved({.mesh = mesh,
                                 .fibres = {},
                                 .material = bone,
                                 .moves = {deform(mesh, surface_points(mesh), pulled(along, bone))},
                                 .loads = {}});
    const Stress exact = exact_stress(pulled(along, bone), bone);
    const double pull = exact[0] + exact[1] + exact[2];  // all of it lies along the stretch
    double along_error = 0.0, sideways = 0.0;
    for (const auto& s : results.stress_Pa) {
        const Matrix3 tensor{{{s[0], s[3], s[5]}, {s[3], s[1], s[4]}, {s[5], s[4], s[2]}}};
        const Point force = times(tensor, along);
        const double lengthwise = geometry::dot(force, along);
        along_error = std::max(along_error, std::abs(lengthwise - pull) / pull);
        Stress rest = s;
        const std::array<double, 6> axis{along[0] * along[0], along[1] * along[1], along[2] * along[2],
                                         along[0] * along[1], along[1] * along[2], along[0] * along[2]};
        for (std::size_t i = 0; i < 6; ++i) rest[i] -= lengthwise * axis[i];
        sideways = std::max(sideways, size_of(rest) / pull);
    }
    INFO(std::format("pull {:.4e} Pa, error {:.2e} along and {:.2e} sideways", pull, along_error, sideways));
    CHECK(along_error < 1e-3);
    CHECK(sideways < 1e-3);
}

// The plan asks for the fixed length. The other deformation also shows the passive stress beside it.
TEST_CASE("TST-MUS-102 active fibres add the exact stress to a biceps", "[febio][verification]") {
    const double activation = GENERATE(0.0, 0.5, 1.0);
    const auto [name, F] = GENERATE(table<std::string, Matrix3>(
        {{"fixed length", {{{1, 0, 0}, {0, 1, 0}, {0, 0, 1}}}}, {"stretch, shear, and turn", mixed}}));
    // Not along an axis, so a wrong order of rows and columns or doubled axes would show.
    const Point fibre = (1.0 / std::sqrt(14.0)) * Point{1.0, 2.0, 3.0};
    const auto& mesh = coarse_biceps();
    febio::Material material = muscle;
    material.activation = activation;
    const auto results = solved({.mesh = mesh,
                                 .fibres = std::vector(mesh.tets.size(), fibre),
                                 .material = material,
                                 .moves = {deform(mesh, surface_points(mesh), F)},
                                 .loads = {}});
    const auto exact = exact_stress(F, material, fibre);
    double worst = 0.0;  // compared with the peak stress, since the exact stress can be zero
    for (const auto& found : results.stress_Pa) {
        Stress difference{};
        for (std::size_t i = 0; i < 6; ++i) difference[i] = found[i] - exact[i];
        worst = std::max(worst, size_of(difference) / material.active_stress_Pa);
    }
    INFO(std::format("{}, activation {}: worst error {:.2e} of the peak stress", name, activation, worst));
    CHECK(worst < 1e-6);
}

TEST_CASE("resting fibres and viscosity add the exact stress to a biceps", "[febio][verification]") {
    const bool keeps_volume = GENERATE(false, true);
    const auto [name, F] = GENERATE(table<std::string, Matrix3>(
        {{"stretched fibres", mixed}, {"pressed fibres", {{{0.9, 0.1, 0}, {0, 0.8, 0}, {0, 0, 0.7}}}}}));
    const Point fibre = (1.0 / std::sqrt(14.0)) * Point{1.0, 2.0, 3.0};
    const auto& mesh = coarse_biceps();
    febio::Material material = muscle;
    material.keeps_volume = keeps_volume;
    material.passive_stress_Pa = 40e3;
    material.passive_growth = 8.0;
    auto exact = exact_stress(F, material, fibre);
    // F grows evenly from none, so the speed at the end is (F - I) / time, and D = (F - I) F^-1 / time made
    // symmetric. The added stress is 2 * viscosity * (D - trace(D) / 3).
    material.viscosity_Pa_s = 9e3;
    const double viscosity = material.viscosity_Pa_s;
    const double seconds = 0.5;
    Matrix3 change = F;
    for (std::size_t i = 0; i < 3; ++i) change[i][i] -= 1.0;
    const Matrix3 speed = product(change, inverse(F));  // still to be divided by the time
    const double third = (speed[0][0] + speed[1][1] + speed[2][2]) / 3.0;
    for (std::size_t i = 0; i < 3; ++i) {
        exact[i] += 2.0 * viscosity * (speed[i][i] - third) / seconds;
        const std::size_t j = (i + 1) % 3;  // xy, yz, and zx
        exact[3 + i] += viscosity * (speed[i][j] + speed[j][i]) / seconds;
    }
    const auto results = solved({.mesh = mesh,
                                 .fibres = std::vector(mesh.tets.size(), fibre),
                                 .material = material,
                                 .moves = {deform(mesh, all_points(mesh), F)},
                                 .loads = {},
                                 .seconds = seconds});
    const double error = worst_error(results.stress_Pa, std::vector(mesh.tets.size(), exact));
    INFO(std::format("{}: worst relative error {:.2e}", name, error));
    CHECK(error < 1e-6);
}

TEST_CASE("each element of a biceps uses its own fibre direction", "[febio][verification]") {
    const auto& mesh = coarse_biceps();
    std::mt19937 random(7);
    std::normal_distribution<double> number;
    std::vector<Point> fibres(mesh.tets.size());
    for (auto& fibre : fibres) {
        fibre = {number(random), number(random), number(random)};
        fibre = (1.0 / geometry::length(fibre)) * fibre;
    }
    const auto results = solved({.mesh = mesh,
                                 .fibres = fibres,
                                 .material = muscle,
                                 .moves = {deform(mesh, all_points(mesh), mixed)},
                                 .loads = {}});
    std::vector<Stress> exact;
    for (const auto& fibre : fibres) exact.push_back(exact_stress(mixed, muscle, fibre));
    const double error = worst_error(results.stress_Pa, exact);
    INFO(std::format("worst relative error {:.2e} in {} elements", error, fibres.size()));
    CHECK(error < 1e-6);
}

TEST_CASE("moving and turning a femur makes no stress", "[febio][verification]") {
    const double c = std::cos(std::numbers::pi / 6.0), s = std::sin(std::numbers::pi / 6.0);
    const Matrix3 turn{{{c, -s, 0.0}, {s, c, 0.0}, {0.0, 0.0, 1.0}}};
    const auto& mesh = coarse_femur();
    auto move = deform(mesh, surface_points(mesh), turn);
    for (auto& distance : move.distance_m) distance = distance + Point{0.1, -0.2, 0.05};
    const auto results =
        solved({.mesh = mesh, .fibres = {}, .material = bone, .moves = {move}, .loads = {}, .steps = 3});
    double worst = 0.0;
    for (const auto& stress : results.stress_Pa) worst = std::max(worst, size_of(stress));
    INFO(std::format("largest stress {:.2e} of Young's modulus", worst / bone.youngs_modulus_Pa));
    CHECK(worst < 1e-9 * bone.youngs_modulus_Pa);
}

namespace {

/// Held at the low end and pressed at the high end, along its length and a little to the side.
febio::Model pressed_femur(const geometry::Mesh& mesh) {
    const Point along = geometry::long_axis(mesh.points);
    return {.mesh = mesh,
            .fibres = {},
            .material = bone,
            .moves = {hold(geometry::select_along(mesh.points, along, 0.0, 0.05))},
            .loads = {{geometry::select_along(mesh.points, along, 0.95, 1.0),
                       -700.0 * along + Point{50.0, 0.0, 0.0}}}};
}

/// Both tendons held, with fibres from one to the other. Tendon takes the lowest 25 % and the highest 28 % of
/// this muscle's length and is far stiffer than muscle, so it stands still. Passive stiffness is above that
/// of real resting muscle: a softer one cannot balance full activation once fibres are past their best
/// length.
febio::Model held_biceps(const geometry::Mesh& mesh, double activation, double poisson_ratio) {
    const Point along = geometry::long_axis(mesh.points);
    const auto low = geometry::select_along(mesh.points, along, 0.0, 0.25);
    const auto high = geometry::select_along(mesh.points, along, 0.72, 1.0);
    const auto fibres = geometry::make_fibres(mesh, low, high);
    REQUIRE(fibres);
    febio::Model model{.mesh = mesh,
                       .fibres = fibres.value(),
                       .material = muscle,
                       .moves = {hold(low), hold(high)},
                       .loads = {}};
    model.material.youngs_modulus_Pa = 500e3;
    model.material.activation = activation;
    model.material.poisson_ratio = poisson_ratio;
    return model;
}

}  // namespace

TEST_CASE("a pressed femur is held by equal and opposite forces and moments", "[febio][verification]") {
    auto model = pressed_femur(coarse_femur());
    const bool also_on_a_held_point = GENERATE(false, true);
    if (also_on_a_held_point) model.loads.push_back({{model.moves[0].points[0]}, {0.0, 300.0, 0.0}});
    const auto results = solved(model);
    const Point load = model.loads[0].force_N;
    Balance sum, moment_of_load;
    add_forces(sum, model, results, model.moves[0].points);
    for (const auto& one : model.loads) add_forces(sum, model, results, one.points, one.force_N);
    add_forces(moment_of_load, model, results, model.loads[0].points, load);
    const double force_error = geometry::length(sum.force) / geometry::length(load);
    const double moment_error = geometry::length(sum.moment) / geometry::length(moment_of_load.moment);
    INFO(std::format("left over: {:.2e} of the force, {:.2e} of the moment", force_error, moment_error));
    CHECK(force_error < 1e-6);
    CHECK(moment_error < 1e-6);
}

TEST_CASE("a femur moves by the same distance per newton under small and large loads",
          "[febio][verification]") {
    auto model = pressed_femur(coarse_femur());
    const Point load = (1.0 / 700.0) * model.loads[0].force_N;
    const auto moved_by = [&](double newtons) {
        model.loads[0].force_N = newtons * load;
        const auto results = solved(model);
        Point tip{};
        for (const auto i : model.loads[0].points) tip = tip + results.move_m[static_cast<std::size_t>(i)];
        CHECK(results.rounding_N < 1e-4);  // far below every load here
        return geometry::length(tip) / static_cast<double>(model.loads[0].points.size());
    };
    // A pressed bone that has bent gives the load a longer arm, so it moves a little more per newton. While
    // that part is small, it grows in proportion to the load (Euler 1744). Rounding would not.
    const double at_1 = moved_by(1.0);
    const double more_per_N = (moved_by(10.0) / 10.0 / at_1 - 1.0) / 9.0;
    CHECK(std::abs(more_per_N) < 1e-3);
    CHECK(std::abs(moved_by(0.1) / 0.1 / at_1 - 1.0 + 0.9 * more_per_N) < 1e-4);
    const double at_700 = moved_by(700.0) / 700.0 / at_1 - 1.0;
    INFO(std::format("{:.3e} more per newton at 700 N, {:.3e} expected", at_700, 699.0 * more_per_N));
    CHECK(std::abs(at_700 / (699.0 * more_per_N) - 1.0) < 0.1);
    CHECK(moved_by(0.0) < 1e-12);
}

TEST_CASE("an active biceps pulls both ends inwards and harder with more activation",
          "[febio][verification]") {
    const auto& mesh = coarse_biceps();
    const Point along = geometry::long_axis(mesh.points);
    double before = 0.0;
    for (const double activation : {0.25, 0.5, 1.0}) {
        const auto model = held_biceps(mesh, activation, muscle.poisson_ratio);
        const auto results = solved(model);
        Balance low, high;
        add_forces(low, model, results, model.moves[0].points);
        add_forces(high, model, results, model.moves[1].points);
        const double pull = geometry::length(high.force);
        INFO(std::format(
            "activation {}: {:.3f} N at the low end, {:.3f} N at the high end, left over {:.2e} N",
            activation, geometry::dot(low.force, along), geometry::dot(high.force, along),
            geometry::length(low.force + high.force)));
        // The holder pulls outwards on a muscle that pulls inwards.
        CHECK(geometry::dot(low.force, along) < 0.0);
        CHECK(geometry::dot(high.force, along) > 0.0);
        CHECK(geometry::length(low.force + high.force) < 1e-6 * pull);
        CHECK(pull > before);
        before = pull;
    }
}

// Measures only. It does not carry out TST-MESH-103, which needs a problem with a known answer.
TEST_CASE("tip movement of the pressed femur with three element sizes", "[febio][verification][measure]") {
    std::string report;
    for (const auto& [size_mm, max_move_mm] :
         {std::pair(20.0, 2.0), std::pair(10.0, 1.0), std::pair(7.0, 0.7)}) {
        const auto model = pressed_femur(mesh_of(std::string(femur), size_mm, max_move_mm));
        const auto results = solved(model);
        Point tip{};
        for (const auto i : model.loads[0].points) tip = tip + results.move_m[static_cast<std::size_t>(i)];
        tip = (1.0 / static_cast<double>(model.loads[0].points.size())) * tip;
        report += std::format("size {} mm: {} elements, tip moves {:.5f} mm\n", size_mm,
                              model.mesh.tets.size(), 1e3 * geometry::length(tip));
    }
    WARN(report);
}

TEST_CASE("FEBio uses Pardiso when it was built with it", "[febio][contract]") {
    const files::ScratchFolder folder;
    REQUIRE(febio::solve(pressed_femur(coarse_femur()), folder.path(), limit));
    const auto messages = files::read_all(folder.path() / "messages.txt");
    REQUIRE(messages);
    const bool pardiso = messages.value().find("Default linear solver: pardiso") != std::string::npos;
    const bool skyline = messages.value().find("Default linear solver: skyline") != std::string::npos;
    if (skyline) WARN("This FEBio has no Pardiso, so it uses Skyline, which is slow for large models");
    CHECK(pardiso != skyline);
}

TEST_CASE("wrong inputs for FEBio are named before it runs", "[febio][unit]") {
    const auto good = held_biceps(coarse_biceps(), 0.5, 0.45);
    REQUIRE(code_of(good) == "none");
    auto bad = good;
    const double not_a_number = std::numeric_limits<double>::quiet_NaN();
    std::string expected = "E-INPUT";

    SECTION("Young's modulus of zero") { bad.material.youngs_modulus_Pa = 0.0; }
    SECTION("Young's modulus is not a number") { bad.material.youngs_modulus_Pa = not_a_number; }
    SECTION("Poisson's ratio 0.5") { bad.material.poisson_ratio = 0.5; }
    SECTION("Poisson's ratio -1") { bad.material.poisson_ratio = -1.0; }
    SECTION("negative density") { bad.material.density_kg_m3 = -1.0; }
    SECTION("negative active stress") { bad.material.active_stress_Pa = -1.0; }
    SECTION("activation above 1") { bad.material.activation = 1.1; }
    SECTION("width of zero") { bad.material.force_length_width = 0.0; }
    SECTION("passive stress is not a number") { bad.material.passive_stress_Pa = not_a_number; }
    SECTION("negative growth of the passive stress") { bad.material.passive_growth = -1.0; }
    SECTION("negative viscosity") { bad.material.viscosity_Pa_s = -1.0; }
    SECTION("no steps") { bad.steps = 0; }
    SECTION("a run of no time") { bad.seconds = 0.0; }
    SECTION("a tolerance of zero") { bad.tolerance = 0.0; }
    SECTION("a curve that goes back in time") { bad.activation_curve = {{0.0, 0.0}, {0.5, 1.0}, {0.5, 0.0}}; }
    SECTION("a curve above 1") { bad.movement_curve = {{0.0, 0.0}, {1.0, 1.5}}; }
    SECTION("middle points for some elements only") { bad.mesh.middles.resize(1); }
    SECTION("a middle point does not exist") {
        bad.mesh = geometry::add_middle_points(bad.mesh);
        bad.mesh.middles[3][5] = -1;
    }
    SECTION("middle points in Gmsh's order") {
        bad.mesh = geometry::add_middle_points(bad.mesh);
        std::swap(bad.mesh.middles[3][4], bad.mesh.middles[3][5]);
        expected = "E-MESH";
    }
    SECTION("no elements") { bad.mesh.tets.clear(); }
    SECTION("an element names a missing point") {
        bad.mesh.tets[3][1] = static_cast<std::int32_t>(bad.mesh.points.size());
    }
    SECTION("a mesh point is not a number") { bad.mesh.points[5][2] = not_a_number; }
    SECTION("an element is inside out") {
        std::swap(bad.mesh.tets[3][0], bad.mesh.tets[3][1]);
        expected = "E-MESH";
    }
    SECTION("a fibre is missing") { bad.fibres.pop_back(); }
    SECTION("a fibre has no direction") { bad.fibres[2] = {}; }
    SECTION("a distance is missing") { bad.moves[0].distance_m.pop_back(); }
    SECTION("a distance is not a number") { bad.moves[0].distance_m[0][0] = not_a_number; }
    SECTION("a moved point does not exist") { bad.moves[0].points[0] = -1; }
    SECTION("a move without points") { bad.moves.push_back({}); }
    SECTION("a point in two moves") { bad.moves[1].points[0] = bad.moves[0].points[0]; }
    SECTION("nothing is held") { bad.moves.clear(); }
    SECTION("only two points are held") {
        bad.moves.pop_back();
        bad.moves[0].points.resize(2);
        bad.moves[0].distance_m.resize(2);
    }
    SECTION("a loaded point does not exist") { bad.loads = {{{1'000'000}, {1.0, 0.0, 0.0}}}; }
    SECTION("a load without points") { bad.loads = {{{}, {1.0, 0.0, 0.0}}}; }
    SECTION("a load is not a number") { bad.loads = {{{0}, {not_a_number, 0.0, 0.0}}}; }
    SECTION("a point no element uses") {
        bad.mesh.points.push_back(bad.mesh.points[0]);
        bad.loads = {{{static_cast<std::int32_t>(bad.mesh.points.size()) - 1}, {1.0, 0.0, 0.0}}};
    }
    CHECK(code_of(bad) == expected);
}

// The place of the failure is still missing.
TEST_CASE("part of TST-RUN-105 a run that cannot finish says when and why", "[febio][failure]") {
    const files::ScratchFolder folder;
    SECTION("load far too large") {
        auto model = pressed_femur(coarse_femur());
        model.steps = 1;
        model.loads[0].force_N = 1e6 * model.loads[0].force_N;
        const auto results = febio::solve(model, folder.path(), limit);
        REQUIRE_FALSE(results);
        INFO(results.problem().text);
        CHECK(results.problem().code == "E-CONVERGE");
    }
    SECTION("the load is far too large only after half of the run") {
        auto model = pressed_femur(coarse_femur());
        model.steps = 10;
        model.loads[0].force_N = 1e6 * model.loads[0].force_N;
        model.movement_curve = {{0.0, 0.0}, {0.5, 1e-6}, {0.6, 1.0}};
        const auto results = febio::solve(model, folder.path(), limit);
        REQUIRE_FALSE(results);
        const auto& problem = results.problem();
        INFO(problem.text << ". " << problem.fix);
        CHECK(problem.code == "E-CONVERGE");
        double percent = 0.0;
        std::string message(200, '\0');
        REQUIRE(std::sscanf(problem.text.c_str(), "FEBio stopped at %lf %% of the run: %199[^\n]", &percent,
                            message.data()) == 2);
        CHECK(percent >= 50.0);
        CHECK(percent < 60.0);
        // FEBio's own words, as they stand in its log.
        const auto log = files::read_all(folder.path() / "model.log").value();
        CHECK(log.find(message.c_str()) != std::string::npos);
        CHECK(problem.fix == "Use more steps, or a smaller load");
    }
    SECTION("no time") {
        const auto results =
            febio::solve(held_biceps(coarse_biceps(), 1.0, 0.45), folder.path(), std::chrono::seconds(0));
        REQUIRE_FALSE(results);
        CHECK(results.problem().code == "E-TOOL");
    }
}

namespace {

/// A tool folder in which a small script takes the place of FEBio.
void write_stand_in(const fs::path& tools, const std::string& script) {
    fs::create_directories(tools / "febio" / "bin");
    const auto program = tools / "febio" / "bin" / "febio4";
    REQUIRE(files::write_safely(program, "#!/bin/sh\n" + script));
    fs::permissions(program, fs::perms::owner_all);
}

}  // namespace

TEST_CASE("the number of cores reaches FEBio", "[febio][contract]") {
    const auto model = pressed_femur(coarse_femur());
    const files::ScratchFolder folder, tools;
    write_stand_in(tools.path(), "echo $OMP_NUM_THREADS $MKL_NUM_THREADS > cores.txt\n");
    const tests::ToolFolder use_stand_in(tools.path());
    for (const int cores : {1, 3}) {
        CHECK_FALSE(febio::solve(model, folder.path(), limit, cores));
        CHECK(files::read_all(folder.path() / "cores.txt").value() == std::format("{0} {0}\n", cores));
    }
}

TEST_CASE("results of FEBio that are missing or short or old are never accepted", "[febio][failure]") {
    const auto model = pressed_femur(coarse_femur());
    const auto real = engine::find_tool("febio", "febio4");
    REQUIRE(real);
    const std::string run_it = std::format("'{}' \"$@\"\n", real.value().string());
    const files::ScratchFolder folder, tools;
    std::string script, expected = "E-RESULT", message;
    SECTION("no results, with good ones of an earlier run in the folder") {
        REQUIRE(febio::solve(model, folder.path(), limit));
        script = "exit 0\n";
    }
    SECTION("the last line is cut off") {
        script = run_it + "head -n -1 points.txt > p && mv p points.txt\n";
    }
    SECTION("a line in the middle is gone") { script = run_it + "sed -i 20d elements.txt\n"; }
    SECTION("a value is not a number") {
        script = run_it + "sed -i '20s/,.*/,nan,0,0,0,0,0,1/' elements.txt\n";
    }
    SECTION("the results are of an earlier time") {
        script = run_it + "sed -i 's/^\\*Time.*/*Time  = 0.4/' points.txt\n";
        expected = "E-CONVERGE";
    }
    SECTION("the program crashes") {
        script = "echo out of luck\nkill -SEGV $$\n";
        expected = "E-TOOL";
        message = "out of luck";
    }
    SECTION("the program refuses the file") {
        script = "sed -i 's/type=\"neo-Hookean\"/type=\"unknown\"/' model.feb\n" + run_it;
        expected = "E-TOOL";
        message = "invalid value for attribute \"type\"";
    }
    write_stand_in(tools.path(), script);
    const tests::ToolFolder use_stand_in(tools.path());
    const auto results = febio::solve(model, folder.path(), limit);
    REQUIRE_FALSE(results);
    INFO(results.problem().text);
    CHECK(results.problem().code == expected);
    CHECK(results.problem().text.find(message) != std::string::npos);
}
