// The same rules for every tool of a job. Each test goes through the lists of tools, so a new solver or
// mesher is tested as soon as it is added. A small stand-in of each is linked to this program.
#include <signal.h>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/generators/catch_generators_range.hpp>
#include <fstream>
#include <thread>

#include "adapters/commands/file_commands.hpp"
#include "adapters/contract/mesher.hpp"
#include "adapters/contract/solver.hpp"
#include "core/commands/session.hpp"
#include "core/files/atomic_write.hpp"
#include "core/files/scratch.hpp"
#include "engine/commands/study_commands.hpp"
#include "engine/process/process.hpp"
#include "engine/study/check.hpp"
#include "engine/study/keep.hpp"
#include "engine/study/study.hpp"
#include "tests/engine_folder.hpp"
#include "tests/mesh_of.hpp"
#include "tests/tool_folder.hpp"

namespace fs = std::filesystem;
using namespace matrix;
using Catch::Approx;

namespace {

/// The tools add themselves when the program starts, so they are asked for only after that. The studies here
/// push a bone, so they are for every solver of structures. For a flow, see tests/integration/test_flow.py.
auto list_solvers() {
    commands::add_file_tools();
    auto all = adapters::list_solvers();
    std::erase_if(all, [](const auto& solver) {
        const auto physics = solver->abilities().physics;
        return std::ranges::find(physics, "structure") == physics.end();
    });
    return all;
}
auto list_meshers() {
    commands::add_file_tools();
    return adapters::list_meshers();
}

constexpr const char* kStudy = R"(format: 1
study: moved
part: {{name: femur, file: {0}, units: mm}}
mesh: {{file: {1}}}
regions:
  low: {{along: [0, 0.1]}}
  high: {{along: [0.9, 1]}}
material:
  name: bone
  density: {{value: 1900 kg/m^3, source: a test}}
  mechanical:
    model: neo-Hookean
    parameters:
      youngs_modulus: {{value: 19.9 GPa, source: a test}}
      poisson_ratio: {{value: 0.3, source: a test}}
steps:
  - id: push
    solver: {2}
    conditions:
      - {{kind: hold, where: low}}
      - {{kind: move, where: high, value: [0 mm, 0 mm, -0.1 mm]}}
    settings: {{steps: {3}}}
{4}
)";

/// Folders with a space and other letters, for every tool must take them.
struct Place {
    files::ScratchFolder scratch;
    fs::path folder = scratch.path() / "a place für ü";
    fs::path mesh = folder / "femur.msh";

    Place() {
        commands::add_file_tools();
        fs::create_directories(folder);
        static const auto coarse = tests::mesh_of(tests::body_part("FJ3365"), 20.0, 2.0);
        REQUIRE(geometry::write_msh(mesh, coarse).ok());
    }
    [[nodiscard]] fs::path study(const std::string& solver, int steps, const std::string& more) const {
        const auto shape = tests::anatomy_folder() / "bodyparts3d/obj/FJ3365.obj";
        const auto file = folder / "moved.yaml";
        const auto text = std::format(kStudy, shape.string(), mesh.string(), solver, steps, more);
        REQUIRE(files::write_safely(file, text).ok());
        return file;
    }
};

/// The stand-in is so fast that nobody could stop it. A real solver is slow enough by itself.
std::string slowly(const std::string& solver) {
    return solver == "stand-in-solver" ? "    raw: {pause: 0.1}\n" : "";
}

engine::Prepared prepared_for(const fs::path& study, const fs::path& folder) {
    std::vector<validation::Mistake> mistakes;
    auto prepared = engine::prepare({.study = study, .folder = folder}, mistakes);
    for (const auto& one : mistakes) UNSCOPED_INFO(as_text(one));
    if (!prepared) FAIL(prepared.problem().text);
    return std::move(prepared.value());
}

const engine::Tell kQuiet = [](auto&&...) {};

/// The times in result.pvd, each with a file that can be read.
std::vector<double> times_kept(const fs::path& folder) {
    std::vector<double> times;
    const auto list = files::read_all(folder / engine::kSeries);
    if (!list) return times;
    std::string_view text = list.value();
    const auto after = [&](std::string_view mark) {
        text.remove_prefix(text.find(mark) + mark.size());
        return std::string(text.substr(0, text.find('"')));
    };
    while (text.find("timestep=\"") != std::string_view::npos) {
        times.push_back(std::stod(after("timestep=\"")));
        const auto file = folder / after("file=\"");
        CAPTURE(file);
        CHECK(geometry::read_mesh(file, std::nullopt).ok());
    }
    return times;
}

void check_times(const std::vector<double>& found, const std::vector<double>& wanted) {
    REQUIRE(found.size() == wanted.size());
    for (std::size_t i = 0; i < wanted.size(); ++i) CHECK(found[i] == Approx(wanted[i]).epsilon(1e-9));
}

/// The program that works in this folder, or 0.
int process_in(const fs::path& folder) {
    std::error_code ignored;
    for (const auto& entry : fs::directory_iterator("/proc")) {
        const auto name = entry.path().filename().string();
        if (name.find_first_not_of("0123456789") != std::string::npos) continue;
        if (fs::read_symlink(entry.path() / "cwd", ignored) == folder) return std::stoi(name);
    }
    return 0;
}

/// Waits until so much of the run is solved, as the solver's own messages say.
void wait_for_share(const adapters::Solver& solver, const fs::path& folder, double share) {
    for (int i = 0; i < 6000; ++i) {
        const auto text = files::read_all(folder / adapters::Solver::kMessages);
        if (text && solver.progress(text.value()).share.value_or(0.0) >= share) return;
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    FAIL("The solver does not get on");
}

void add_study_commands_once() {
    static const bool done = [] {
        add_study_commands();
        return true;
    }();
    static_cast<void>(done);
}

constexpr int kManySteps = 200;
const std::string kSaveTenths = "    save: {every: 0.1 s}\n";

void check_rules(const std::vector<std::shared_ptr<const adapters::JobTool>>& tools) {
    const files::ScratchFolder empty;
    for (const auto& tool : tools) {
        CAPTURE(tool->name());
        CHECK_FALSE(tool->label().empty());
        CHECK_FALSE(adapters::check_program(*tool).has_value());
        CHECK_FALSE(adapters::version_of(*tool).value().empty());
        const auto program = tool->program();
        REQUIRE(program.ok());
        if (program.value().empty()) continue;  // it is inside our own program
        {
            const tests::ToolFolder nowhere(empty.path());
            const auto missing = adapters::check_program(*tool);
            REQUIRE(missing.has_value());
            CHECK(missing->code == "E-MISSING");
            CHECK(missing->fix == "Run: " + tool->how_to_get());
            CHECK(adapters::version_of(*tool).problem().code == "E-MISSING");
        }
        // Another program in its place has another version, and one that cannot start is noticed.
        const auto copy = empty.path() / tool->name() / "bin" / program.value().filename();
        fs::create_directories(copy.parent_path());
        REQUIRE(files::write_safely(copy, "#!/bin/sh\nexit 0\n").ok());
        fs::permissions(copy, fs::perms::owner_all);
        const tests::ToolFolder other(empty.path());
        CHECK(adapters::version_of(*tool).value() == "unknown");
        CHECK_FALSE(adapters::check_program(*tool).has_value());
        REQUIRE(files::write_safely(copy, "#!/bin/sh\nexit 127\n").ok());
        fs::permissions(copy, fs::perms::owner_all);
        const auto broken = adapters::check_program(*tool);
        REQUIRE(broken.has_value());
        CHECK(broken->text == tool->name() + " is broken");
    }
}

}  // namespace

TEST_CASE("TST-RUN-130 results are saved at the times asked for", "[engine][solver]") {
    const auto solver = GENERATE(from_range(list_solvers()));
    CAPTURE(solver->name());
    const Place place;
    const auto [save, times] = GENERATE(table<std::string, std::vector<double>>(
        {{"every_steps: 1", {0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9, 1.0}},
         {"every_steps: 3", {0.3, 0.6, 0.9, 1.0}},
         {"every: 0.1 s", {0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9, 1.0}},
         {"at: [0.05 s, 0.25 s, 700 ms]", {0.05, 0.25, 0.7, 1.0}}}));
    CAPTURE(save);
    const auto study = place.study(solver->name(), 10, "    save: {" + save + "}\n");
    const auto run = engine::run_study(prepared_for(study, place.folder / "out"), kQuiet, false);
    if (!run) FAIL(run.problem().text);
    check_times(times_kept(place.folder / "out"), times);
    const auto moments = fs::directory_iterator(place.folder / "out" / engine::kMoments);
    CHECK(static_cast<std::size_t>(std::distance(begin(moments), end(moments))) == times.size() - 1);
    // The end has the whole movement of the study.
    const auto moved = std::ranges::count_if(run.value().solved.move_m, [](const geometry::Point& move) {
        return std::abs(move[0]) < 1e-12 && std::abs(move[1]) < 1e-12 && std::abs(move[2] + 1e-4) < 1e-12;
    });
    CHECK(moved > 10);
}

TEST_CASE("without a word on saving, a run keeps only its end", "[engine][solver]") {
    const auto solver = GENERATE(from_range(list_solvers()));
    CAPTURE(solver->name());
    const Place place;
    const auto study = place.study(solver->name(), 2, "");
    REQUIRE(engine::run_study(prepared_for(study, place.folder / "out"), kQuiet, false).ok());
    CHECK(fs::exists(place.folder / "out/result.vtu"));
    for (const char* name : {"result.pvd", "moments", "go_on.json"}) {
        CHECK_FALSE(fs::exists(place.folder / "out" / name));
    }
}

TEST_CASE("the solver of a study that saves also takes curves of the user", "[engine][febio]") {
    const Place place;
    const std::string curve = "{id: 3, type: loadcurve, interpolate: LINEAR, points: {pt: [[0, 0], [1, 1]]}}";
    const auto study = place.study(
        "febio", 10, "    save: {every: 0.5 s}\n    raw: {LoadData: {load_controller: " + curve + "}}\n");
    const auto run = engine::run_study(prepared_for(study, place.folder / "out"), kQuiet, false);
    if (!run) FAIL(run.problem().text);
    check_times(times_kept(place.folder / "out"), {0.5, 1.0});
}

TEST_CASE("TST-RUN-131 the folder of a run is complete", "[engine][solver]") {
    const auto solver = GENERATE(from_range(list_solvers()));
    const std::string how = GENERATE("ended", "stopped", "killed");
    CAPTURE(solver->name(), how);
    const Place place;
    const auto folder = place.folder / "out";
    const auto study = place.study(solver->name(), kManySteps, slowly(solver->name()) + kSaveTenths);
    auto prepared = prepared_for(study, folder);
    std::atomic<bool> stop = false;
    std::jthread other([&] {
        if (how == "ended") return;
        wait_for_share(*solver, folder, 0.33);
        if (how == "stopped") stop = true;
        if (how == "killed") ::kill(process_in(folder), SIGKILL);
    });
    const auto run = engine::run_study(std::move(prepared), kQuiet, stop);
    other.join();
    CHECK(run.ok() == (how == "ended"));
    for (const char* name : {"study.yaml", "settings.yaml", "mesh.msh", "messages.txt", "result.pvd"}) {
        CAPTURE(name);
        CHECK(fs::exists(folder / name));
    }
    const auto times = times_kept(folder);
    if (how == "ended") {
        const auto summary = Json::parse(files::read_all(folder / "summary.json").value());
        CHECK_FALSE(summary["versions"][solver->name()].get<std::string>().empty());
        CHECK(times.size() == 10);
    } else {
        CHECK(run.problem().code == "E-TOOL");
        CHECK(times.size() >= 3);
        CHECK(times.size() < 10);
        CHECK_FALSE(fs::exists(folder / "result.vtu"));  // only the end has this name
        CHECK(fs::exists(folder / "error.json") == (how == "killed"));
    }
}

TEST_CASE("TST-RUN-132 a run can go on, with the same end", "[engine][solver]") {
    const auto solver = GENERATE(from_range(list_solvers()));
    CAPTURE(solver->name());
    const Place place;
    const auto study = place.study(solver->name(), kManySteps, slowly(solver->name()) + kSaveTenths);
    const auto whole = engine::run_study(prepared_for(study, place.folder / "whole"), kQuiet, false);
    REQUIRE(whole.ok());

    const auto folder = place.folder / "out";
    std::vector<validation::Mistake> mistakes;
    CHECK(engine::prepare_to_go_on(place.folder / "whole", mistakes).problem().code == "E-INPUT");
    CHECK(engine::prepare_to_go_on(folder, mistakes).problem().code == "E-CHECKPOINT");
    {
        auto prepared = prepared_for(study, folder);
        std::atomic<bool> stop = false;
        const std::jthread other([&] {
            wait_for_share(*solver, folder, 0.55);
            stop = true;
        });
        REQUIRE_FALSE(engine::run_study(std::move(prepared), kQuiet, stop).ok());
    }
    if (!solver->abilities().can_go_on) {
        CHECK(engine::prepare_to_go_on(folder, mistakes).problem().code == "E-CHECKPOINT");
        return;
    }
    auto prepared = engine::prepare_to_go_on(folder, mistakes);
    REQUIRE(prepared.ok());
    const auto run = engine::run_study(std::move(prepared.value()), kQuiet, false);
    if (!run) FAIL(run.problem().text);
    CHECK(fs::exists(folder / "messages-1.txt"));
    check_times(times_kept(folder), times_kept(place.folder / "whole"));
    const auto farthest = [](const engine::FinishedRun& one) {
        return std::ranges::max(one.solved.move_m, {}, geometry::length);
    };
    const double scale = geometry::length(farthest(whole.value()));
    double difference = 0.0;
    for (std::size_t i = 0; i < whole.value().solved.move_m.size(); ++i) {
        difference = std::max(
            difference, geometry::length(run.value().solved.move_m[i] - whole.value().solved.move_m[i]));
    }
    CHECK(difference <= 1e-6 * scale);
    CHECK(run.value().summary["results"]["largest_von_mises_Pa"].get<double>() ==
          Approx(whole.value().summary["results"]["largest_von_mises_Pa"].get<double>()).epsilon(1e-6));

    // Another study is not the same run.
    fs::remove(folder / "summary.json");
    static_cast<void>(
        place.study(solver->name(), kManySteps, slowly(solver->name()) + "    save: {every: 0.2 s}\n"));
    CHECK(engine::prepare_to_go_on(folder, mistakes).problem().code == "E-CHECKPOINT");
}

TEST_CASE("TST-RUN-132 a stopped run goes on by command in the engine", "[engine][solver]") {
    const tests::EngineFolder engine;
    const Place place;
    add_study_commands_once();
    Session session("test");
    const auto solver = GENERATE(from_range(list_solvers()));
    CAPTURE(solver->name());
    // The engine knows the stand-in only by this. Real solvers are started without it.
    if (solver->name() == "stand-in-solver") ::setenv("LD_PRELOAD", MATRIX_STAND_IN, 1);
    const auto folder = place.folder / "out";
    const auto study = place.study(solver->name(), kManySteps, slowly(solver->name()) + kSaveTenths);
    const auto run = [&](const std::string& name, const Json& inputs) {
        auto result = session.execute({name, inputs});
        if (!result) FAIL(result.problem().code << ": " << result.problem().text);
        return result.value().value;
    };
    const Json this_run{{"run", folder.string()}};
    run("RunStudy", {{"study", study.string()}, {"folder", folder.string()}, {"wait", false}});
    CHECK(session.execute({"ResumeRun", this_run}).problem().code == "E-INPUT");  // it is still at work
    wait_for_share(*solver, folder, 0.33);
    CHECK(run("StopRun", this_run)["state"] == "stopped");
    CHECK(times_kept(folder).size() >= 3);
    CHECK(run("ResumeRun", this_run)["state"] == "ok");
    CHECK(times_kept(folder).size() == 10);
    CHECK(session.execute({"ResumeRun", this_run}).problem().code == "E-INPUT");  // it is finished
    ::unsetenv("LD_PRELOAD");
}

TEST_CASE("TST-TOOL-133 every tool of a job follows the same rules", "[engine][solver]") {
    std::vector<std::shared_ptr<const adapters::JobTool>> tools;
    for (const auto& one : list_solvers()) tools.push_back(one);
    for (const auto& one : list_meshers()) tools.push_back(one);
    REQUIRE(tools.size() >= 4);  // each stand-in, and at least one real tool of each job
    check_rules(tools);
}

// tests/CMakeLists.txt knows this name, and turns the test off where OpenFOAM is missing.
TEST_CASE("TST-TOOL-133 the solver of a flow follows the same rules", "[engine][solver][openfoam]") {
    commands::add_file_tools();
    const auto solver = adapters::find_solver("openfoam");
    REQUIRE(solver.ok());
    check_rules({solver.value()});
}

TEST_CASE("TST-TOOL-133 every mesher follows the same rules", "[mesher]") {
    commands::add_file_tools();
    const auto mesher = GENERATE(from_range(list_meshers()));
    CAPTURE(mesher->name());
    const auto bone = tests::body_part("FJ3365");
    const double volume = geometry::find_problems(bone).volume_m3;
    const auto made = mesher->mesh(bone, {.size_m = 0.006, .max_change_m = 0.0006});
    REQUIRE(made.ok());
    const auto quality = geometry::check_quality(made.value());
    CHECK(quality.inverted.empty());
    CHECK(quality.volume_m3 == Approx(volume).epsilon(0.05));
    CHECK(mesher->mesh({}, {.size_m = 0.006, .max_change_m = 0.0006}).problem().code == "E-SHAPE");
    CHECK(mesher->mesh(bone, {.size_m = 0.006, .max_change_m = 0.0006, .own = {{"no-such", "1"}}})
              .problem()
              .code == "E-INPUT");
    const std::atomic<bool> stop = true;
    CHECK(mesher->mesh(bone, {.size_m = 0.006, .max_change_m = 0.0006, .stop = &stop}).problem().code ==
          "E-TOOL");
}

TEST_CASE("TST-TOOL-133 a damaged result of any solver is refused", "[engine][solver]") {
    const auto solver = GENERATE(from_range(list_solvers()));
    CAPTURE(solver->name());
    const Place place;
    const auto folder = place.folder / "out";
    auto prepared = prepared_for(place.study(solver->name(), 2, ""), folder);
    const auto study = prepared.reading.study;
    const auto run = engine::run_study(std::move(prepared), kQuiet, false);
    REQUIRE(run.ok());
    results::Regions regions;
    for (const auto& [name, shares] : study.regions) regions[name] = {0};
    const adapters::SolverStep step{study, run.value().mesh, regions, run.value().fibres};
    REQUIRE(solver->read_results(step, folder).ok());
    // Everything that the solver wrote loses its second half.
    for (const auto& entry : fs::directory_iterator(folder)) {
        const auto name = entry.path().filename();
        if (name.extension() == ".txt" && name != "stand-in.txt") {
            fs::resize_file(entry.path(), fs::file_size(entry.path()) / 2);
        }
    }
    CHECK(solver->read_results(step, folder).problem().code == "E-RESULT");
}

TEST_CASE("a solver says what it cannot do, and keeps what belongs to another", "[engine][solver]") {
    const Place place;
    const auto pause = std::string("    stand-in-solver: {pause: 0}\n");
    const auto own = validation::read_study(place.study("stand-in-solver", 2, pause)).value();
    CHECK(own.problems.empty());
    CHECK(own.study.raw_name == "stand-in-solver");
    CHECK(own.study.raw.contains("pause"));

    // The same file with another solver: the section stays, and is not read.
    const auto other = validation::read_study(place.study("febio", 2, pause)).value();
    CHECK(other.problems.empty());
    CHECK(other.study.raw.is_null());

    auto study = own.study;
    study.conditions.push_back({"load", "high", {0.0, 0.0, 1.0}});
    study.activation = 1.0;
    study.models.emplace_back("active fiber stress");
    study.physics = {"flow"};
    const auto& stand_in = *adapters::find_solver("stand-in-solver").value();
    const auto list = adapters::does_not_fit(study, stand_in);
    REQUIRE(list.size() == 4);
    CHECK(list[0].text == "The stand-in does not know the physics \"flow\"");
    for (const auto& one : list) CHECK(one.stops);
    CHECK(adapters::does_not_fit(own.study, *adapters::find_solver("febio").value()).empty());

    const auto wrong = place.study("stand-in-solver", 2, "    raw: {pose: 1}\n");
    const auto problems = engine::check_all(wrong).value();
    REQUIRE(problems.size() == 1);
    CHECK(problems[0].code == "E-NOTFOUND");
    CHECK(problems[0].field == "steps[1].raw");
}
