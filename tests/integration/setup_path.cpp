// The whole path of a study with several parts, through the commands that window, command line, and scripts
// share.
#include <algorithm>
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_vector.hpp>
#include <fstream>
#include <sstream>

#include "adapters/commands/all_commands.hpp"
#include "core/commands/session.hpp"
#include "core/files/atomic_write.hpp"
#include "core/files/scratch.hpp"
#include "core/results/reader.hpp"
#include "tests/anatomy.hpp"
#include "tests/engine_folder.hpp"

namespace fs = std::filesystem;
using namespace matrix;
using Catch::Matchers::Approx;

namespace {

/// A project with one meshed femur, made of compact bone, and two regions on it.
struct Bone {
    files::ScratchFolder scratch;
    tests::EngineFolder engine;
    fs::path folder = scratch.path() / "project";
    Session session{"python"};

    explicit Bone(const std::string& shape = "FJ3365", const std::string& part = "femur",
                  const std::string& size = "20 mm") {
        add_all_commands();
        ::setenv("XDG_CONFIG_HOME", (scratch.path() / "config").c_str(), 1);  // not those of the user
        ::setenv("XDG_STATE_HOME", (scratch.path() / "state").c_str(), 1);
        run("NewProject", {{"path", folder.string()}});
        run("ImportFile", {{"path", tests::body_part_file(shape).string()}, {"units", "mm"}, {"name", part}});
        run("GenerateMesh",
            {{"parts", {part}}, {"size", size}, {"max_change", part == "femur" ? "2 mm" : "0.5 mm"}});
        run("NewStudy", {{"name", "press"}, {"part", part}, {"kind", "parts"}});
        if (part != "femur") return;
        run("SetMaterial", {{"region", "femur"}, {"material", "compact bone"}});
        name_ends();
    }
    void name_ends() {
        run("NameRegion",
            {{"part", "femur"}, {"name", "knee"}, {"faces", {{"by", "along"}, {"share", {0, 0.1}}}}});
        run("NameRegion",
            {{"part", "femur"}, {"name", "hip"}, {"faces", {{"by", "along"}, {"share", {0.9, 1}}}}});
    }
    Json run(const std::string& name, const Json& inputs) {
        INFO(name);
        const auto done = session.execute({name, inputs});
        if (!done) FAIL(name << ": " << done.problem().text << ". " << done.problem().fix);
        return done.value().value;
    }
    Problem refused(const std::string& name, const Json& inputs) {
        const auto done = session.execute({name, inputs});
        REQUIRE_FALSE(done.ok());
        return done.problem();
    }
    std::string study() { return session.text("studies/press.yaml").value(); }
};

/// One field at one saved moment of a run, three numbers for each point.
std::vector<double> field_in(const Json& run, const std::string& file, const std::string& name) {
    const auto read = results::Run::open(fs::path(run["folder"].get<std::string>()) / file);
    if (!read) FAIL(read.problem().text);
    const auto field = read.value().field(name);
    if (!field) FAIL(field.problem().text);
    return field.value().values;
}

/// The last row of tables/forces.csv, or any other, as numbers.
std::vector<std::vector<double>> forces_in(const Json& run) {
    std::ifstream file(fs::path(run["folder"].get<std::string>()) / "tables/forces.csv");
    std::vector<std::vector<double>> rows;
    std::string line;
    REQUIRE(std::getline(file, line));
    while (std::getline(file, line)) {
        std::istringstream words(line);
        rows.emplace_back();
        for (std::string word; std::getline(words, word, ',');) rows.back().push_back(std::stod(word));
    }
    return rows;
}

std::vector<double> times_in(const Json& run) {
    REQUIRE(run["state"] == "ok");
    return run["summary"]["saved_times_s"].get<std::vector<double>>();
}

}  // namespace

TEST_CASE("from a shape to saved results, with undo, save, and open again",
          "[engine][febio][ftetwild][setup]") {
    Bone bone;
    bone.run("AddCondition", {{"study", "press"}, {"kind", "hold"}, {"region", "knee"}});
    const auto before = bone.study();
    bone.run("AddCondition",
             {{"study", "press"}, {"kind", "load"}, {"region", "hip"}, {"value", {"0 N", "0 N", "-100 N"}}});
    const auto after = bone.study();
    REQUIRE(bone.session.undo().ok());
    CHECK(bone.study() == before);
    REQUIRE(bone.session.redo().ok());
    CHECK(bone.study() == after);

    bone.run("ChooseOutputs", {{"study", "press"}, {"values", {"movement", "strain"}}, {"every", "0.25 s"}});
    const auto checked = bone.run("CheckStudy", {{"study", "press"}});
    INFO(checked.dump(1));
    CHECK(checked["ready"] == true);
    const auto run = bone.run("RunStudy", {{"study", "press"}});
    INFO(run.dump(1));
    CHECK_THAT(times_in(run), Approx(std::vector{0.25, 0.5, 0.75, 1.0}));
    CHECK(run["summary"]["balance"]["passed"] == true);
}

TEST_CASE("TST-ADP-134: three steps follow their curves", "[engine][febio][ftetwild][setup]") {
    Bone bone;
    bone.run("SetCurve",
             {{"study", "press"}, {"name", "up"}, {"points", "[[0 s, 0], [1 s, 1], [2 s, 0.25]]"}});
    bone.run("SetCurve", {{"study", "press"},
                          {"name", "jump"},
                          {"points", "[[0 s, 0], [2 s, 0.5], [3 s, 1]]"},
                          {"shape", "steps"}});
    bone.run("AddCondition", {{"study", "press"}, {"kind", "hold"}, {"region", "knee"}, {"always", true}});
    const auto load = [&](const char* force, const char* curve) {
        bone.run("AddCondition", {{"study", "press"},
                                  {"kind", "load"},
                                  {"region", "hip"},
                                  {"value", std::string("[0 N, 0 N, ") + force + "]"},
                                  {"over_time", curve}});
    };
    load("-100 N", "up");
    bone.run("AddStep", {{"study", "press"}, {"name", "less"}, {"steps", 4}});
    load("-100 N", "up");
    bone.run("AddStep", {{"study", "press"}, {"name", "more"}, {"steps", 2}});
    load("-60 N", "jump");
    bone.run("ChooseOutputs", {{"study", "press"}, {"every_steps", 1}});
    const auto run = bone.run("RunStudy", {{"study", "press"}});
    const auto times = times_in(run);
    CHECK_THAT(times, Approx(std::vector{0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9, 1.0, 1.25, 1.5, 1.75,
                                         2.0, 2.5, 3.0}));
    const auto rows = forces_in(run);
    REQUIRE(rows.size() == times.size());
    for (std::size_t i = 0; i < times.size(); ++i) {
        const double t = times[i];
        const double wanted = t <= 1.0 ? 100.0 * t : t <= 2.0 ? 100.0 * (1.0 - 0.75 * (t - 1.0)) : 60.0;
        INFO("at " << t << " s");
        CHECK(rows[i][3] == Catch::Approx(wanted).epsilon(1e-3));
    }
}

TEST_CASE("part of TST-RUN-130: results are saved at exactly the times that were asked for",
          "[engine][febio][ftetwild][setup]") {
    Bone bone;
    bone.run("AddCondition", {{"study", "press"}, {"kind", "hold"}, {"region", "knee"}});
    bone.run("AddCondition",
             {{"study", "press"}, {"kind", "move"}, {"region", "hip"}, {"value", "[0 mm, 0 mm, -0.1 mm]"}});
    const auto saved = [&](Json when) {
        when["study"] = "press";
        bone.run("ChooseOutputs", when);
        return times_in(bone.run("RunStudy", {{"study", "press"}}));
    };
    CHECK_THAT(saved({{"every_steps", 1}}),
               Approx(std::vector{0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9, 1.0}));
    CHECK_THAT(saved({{"every_steps", 3}}), Approx(std::vector{0.3, 0.6, 0.9, 1.0}));
    CHECK_THAT(saved({{"every", "0.1 s"}}),
               Approx(std::vector{0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9, 1.0}));
    CHECK_THAT(saved({{"at", "[0.07 s, 0.5 s, 0.93 s]"}}), Approx(std::vector{0.07, 0.5, 0.93, 1.0}));
}

TEST_CASE("the same study with one part and with a list of parts gives the same numbers",
          "[engine][febio][ftetwild][setup]") {
    Bone bone;
    const auto ends = [&](const char* name, Json share) {
        bone.run("NameRegion", {{"part", "femur"},
                                {"name", name},
                                {"kind", "points"},
                                {"faces", {{"by", "along"}, {"share", share}}}});
    };
    ends("low", {0, 0.1});
    ends("high", {0.9, 1});
    bone.run("AddCondition", {{"study", "press"}, {"kind", "hold"}, {"region", "low"}});
    bone.run("AddCondition",
             {{"study", "press"}, {"kind", "load"}, {"region", "high"}, {"value", "[0 N, 0 N, -100 N]"}});
    bone.run("NewStudy", {{"name", "old"}, {"part", "femur"}, {"kind", "bone"}, {"mesh", "femur mesh"}});
    const auto now = bone.run("RunStudy", {{"study", "press"}}),
               old = bone.run("RunStudy", {{"study", "old"}});
    CHECK(old["summary"]["balance"]["passed"] == true);
    for (const char* name : {"movement", "stress", "reaction"}) {
        INFO(name);
        const auto a = field_in(now, "result.vtu", name), b = field_in(old, "result.vtu", name);
        REQUIRE(a.size() == b.size());
        double most = 0.0, apart = 0.0;
        for (std::size_t i = 0; i < a.size(); ++i) {
            most = std::max(most, std::abs(b[i]));
            apart = std::max(apart, std::abs(a[i] - b[i]));
        }
        CHECK(apart <= 1e-5 * most);  // the plot file of the solver holds seven digits
    }
}

namespace {

/// The third lumbar vertebra on its disk, with the faces where they touch.
struct Spine : Bone {
    Spine() : Bone("FJ3215", "disk", "6 mm") {
        run("ImportFile",
            {{"path", tests::body_part_file("FJ3162").string()}, {"units", "mm"}, {"name", "vertebra"}});
        run("GenerateMesh", {{"parts", {"vertebra"}}, {"size", "8 mm"}, {"max_change", "1 mm"}});
        run("EditMaterial", {{"material", "soft"},
                             {"values",
                              {{"density", "1100 kg/m^3"},
                               {"mechanical.parameters.youngs_modulus", "10 MPa"},
                               {"mechanical.parameters.poisson_ratio", 0.4}}}});
        run("SetMaterial", {{"region", "disk"}, {"material", "soft"}});
        run("SetMaterial", {{"region", "vertebra"}, {"material", "compact bone"}});
        side("disk", "under", "[0, 0, -1]");
        side("disk", "over", "[0, 0, 1]");
        run("NameRegion",
            {{"part", "vertebra"},
             {"name", "plate"},
             {"faces", "[{by: box, low: [-30 mm, -120 mm, 960 mm], high: [30 mm, -70 mm, 985 mm]}]"}});
        run("NameRegion", {{"part", "vertebra"},
                           {"name", "back"},
                           {"faces",
                            {{"by", "box"},
                             {"low", {"-50 mm", "-60 mm", "960 mm"}},
                             {"high", {"50 mm", "-20 mm", "1020 mm"}}}}});
    }
    void side(const char* part, const char* name, const char* direction) {
        run("NameRegion",
            {{"part", part},
             {"name", name},
             {"faces", std::string("{by: side, angle: 50 deg, direction: ") + direction + "}"}});
    }
};

}  // namespace

TEST_CASE("TST-ADP-133: two parts of different materials, tied and sliding",
          "[engine][febio][ftetwild][setup]") {
    Spine spine;
    spine.run("AddPart", {{"study", "press"}, {"part", "vertebra"}});
    spine.run("AddCondition", {{"study", "press"}, {"kind", "hold"}, {"region", "under"}});
    spine.run("AddCondition",
              {{"study", "press"}, {"kind", "move"}, {"region", "back"}, {"value", "[0 mm, 0 mm, -0.2 mm]"}});
    const auto how = GENERATE("tied", "sliding");
    CAPTURE(how);
    spine.run("AddContact", {{"study", "press"}, {"a", "over"}, {"b", "plate"}, {"kind", how}});
    const auto run = spine.run("RunStudy", {{"study", "press"}});
    INFO(run.dump(1));
    times_in(run);
    const auto last = forces_in(run).back();
    CHECK(last[3] > 1.0);
    CHECK(last[3] == Catch::Approx(-last[6]).epsilon(0.01));
    // The two places push against each other, so the summary must not say that no force acts.
    const auto& balance = run["summary"]["balance"];
    CHECK(balance["force_through_the_part_N"].get<double>() >= last[3]);
    CHECK(balance["force_left_over"].is_number());
}

TEST_CASE("TST-ADP-132: each kind of condition acts in the direction that is expected",
          "[engine][febio][ftetwild][setup]") {
    Spine spine;
    const auto add = [&](const char* kind, const char* region, Json value) {
        Json inputs{{"study", "press"}, {"kind", kind}, {"region", region}};
        if (!value.is_null()) inputs["value"] = std::move(value);
        return spine.run("AddCondition", inputs);
    };
    const auto feature = [&](const char* name, Json region, Json values) {
        spine.run("AddPhysics", {{"study", "press"},
                                 {"feature", name},
                                 {"region", std::move(region)},
                                 {"values", std::move(values)}});
    };
    /// How far each point of the disk goes up.
    const auto movements = [&] {
        const auto run = spine.run("RunStudy", {{"study", "press"}});
        INFO(run.dump(1));
        times_in(run);
        const auto moved = field_in(run, "result.vtu", "movement");
        const auto points = spine.session.find("disk mesh").value().settings["points"].get<std::size_t>();
        std::vector<double> up;
        for (std::size_t i = 2; i < 3 * points; i += 3) up.push_back(moved[i]);  // the disk comes first
        return up;
    };
    /// The same where it moves most.
    const auto rises = [&] {
        return std::ranges::max(movements(), {}, [](double one) { return std::abs(one); });
    };
    spine.run("ChooseOutputs", {{"study", "press"}, {"at", "[1 s]"}});
    spine.run("SetValue", {{"item", "press"}, {"name", "steps[0].settings.steps"}, {"value", 4}});
    add("hold", "under", nullptr);
    SECTION("nothing acts") { CHECK(std::abs(rises()) < 1e-9); }
    SECTION("moved") {
        add("move", "over", "[0 mm, 0 mm, 0.2 mm]");
        // The face moves as told, to the last digit. A free edge beside it may bulge a little further.
        const auto up = movements();
        const auto as_told =
            std::ranges::count_if(up, [](double one) { return std::abs(one - 2e-4) < 1e-9; });
        CHECK(as_told >= 3);
        CHECK(std::ranges::max(up) < 3e-4);
    }
    SECTION("pulled") {
        add("load", "over", "[0 N, 0 N, 50 N]");
        CHECK(rises() > 1e-7);
    }
    SECTION("pressed") {
        add("pressure", "over", "50 kPa");
        CHECK(rises() < -1e-7);
    }
    SECTION("weight") {
        add("gravity", "disk", "[0 m/s^2, 0 m/s^2, -5000 m/s^2]");
        CHECK(rises() < -1e-7);
    }
    SECTION("weight in the words of the solver, which counts it the other way round") {
        feature("load/body force", nullptr, {{"force", "[0 N/kg, 0 N/kg, 5000 N/kg]"}});
        CHECK(rises() < -1e-7);
    }
    SECTION("rigid part on springs") {
        spine.run("AddPart", {{"study", "press"}, {"part", "vertebra"}, {"rigid", true}});
        add("move", "vertebra", "[0 mm, 0 mm, 0.3 mm]");
        spine.run(
            "AddCondition",
            {{"study", "press"}, {"kind", "spring"}, {"region", "[over, plate]"}, {"value", "100 N/mm"}});
        const auto pulled = rises();
        CHECK(pulled > 1e-6);
        CHECK(pulled < 3e-4);
    }
    SECTION("a starting speed") {
        spine.run("SetValue", {{"item", "press"}, {"name", "steps[0].settings.dynamic"}, {"value", true}});
        spine.run("SetValue", {{"item", "press"}, {"name", "steps[0].end_time"}, {"value", "10 us"}});
        spine.run("ChooseOutputs", {{"study", "press"}, {"every_steps", 4}});
        feature("initial condition/velocity", "disk", {{"value", "[0 m/s, 0 m/s, 1 m/s]"}});
        CHECK(rises() > 1e-6);
    }
}

TEST_CASE("TST-GEO-131: names stay on their faces when the part is meshed again", "[ftetwild][setup]") {
    Spine spine;
    const auto measure = [&] {
        const auto done = spine.session.execute({"MeasureRegion", {{"region", "picked"}}});
        REQUIRE(done.ok());
        return done.value();
    };
    spine.run("NameRegion", {{"part", "disk"},
                             {"name", "picked"},
                             {"faces", "{by: patch, place: [0 mm, -95 mm, 985 mm], angle: 50 deg}"}});
    const auto before = measure().value;
    const auto middle = [](const Json& facts, std::size_t axis) {
        return 0.5 * (facts["low_m"][axis].get<double>() + facts["high_m"][axis].get<double>());
    };
    for (const char* size : {"4 mm", "8 mm"}) {
        INFO(size);
        spine.run("GenerateMesh", {{"parts", {"disk"}}, {"size", size}, {"max_change", "0.5 mm"}});
        const auto after = measure();
        CHECK(after.warnings.empty());
        CHECK(after.value["area_m2"].get<double>() ==
              Catch::Approx(before["area_m2"].get<double>()).epsilon(0.05));
        for (std::size_t axis = 0; axis < 3; ++axis) {
            CHECK(middle(after.value, axis) == Catch::Approx(middle(before, axis)).margin(8e-3));
        }
    }
}

TEST_CASE("TST-GEO-132: an empty, deleted, or wrong region is refused with its name", "[ftetwild][setup]") {
    Bone bone;
    const auto nothing =
        bone.refused("NameRegion", {{"part", "femur"},
                                    {"name", "none"},
                                    {"faces", {{"by", "ball"}, {"place", {5, 5, 5}}, {"distance", "1 mm"}}}});
    CHECK(nothing.text.find("choose no faces") != std::string::npos);
    CHECK(
        bone.refused("NameRegion", {{"part", "femur"}, {"name", "femur"}, {"faces", {{"by", "all"}}}}).code ==
        "E-INPUT");
    bone.run("AddCondition", {{"study", "press"}, {"kind", "hold"}, {"region", "knee"}});
    CHECK(bone.refused("AddCondition", {{"study", "press"}, {"kind", "hold"}, {"region", "kne"}})
              .text.find("\"knee\"") != std::string::npos);
    bone.run("NameRegion",
             {{"part", "femur"}, {"name", "lower"}, {"faces", {{"by", "along"}, {"share", {0, 0.2}}}}});
    bone.run("DeleteItem", {{"item", "knee"}});
    const auto checked = bone.run("CheckStudy", {{"study", "press"}});
    CHECK(checked["ready"] == false);
    CHECK(checked.dump().find("knee") != std::string::npos);
    CHECK(bone.refused("RunStudy", {{"study", "press"}}).code == "E-CHECK");
}
