#include <algorithm>
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <catch2/matchers/catch_matchers_vector.hpp>

#include "core/files/atomic_write.hpp"
#include "core/files/scratch.hpp"
#include "core/validation/schema.hpp"
#include "core/validation/study.hpp"

namespace fs = std::filesystem;
using namespace matrix;
using namespace matrix::validation;
using Catch::Matchers::Approx;
using Catch::Matchers::ContainsSubstring;

namespace {

const std::string kStudy = R"(format: 1
study: press
parts:
  - {item: femur, material: bone}
  - {item: tibia, rigid: true}
materials:
  bone:
    density: 1.9 g/cm^3
    youngs_modulus: 19.9 GPa
    poisson_ratio: 0.3
    some_tool: {type: own material, E: 3}
curves:
  ramp: {points: [[0 s, 0], [500 ms, 1], [1 s, 0]]}
steps:
  - id: press
    solver: some_tool
    end_time: 1 s
    settings: {steps: 5}
    conditions:
      - {kind: hold, name: hold, where: low, axes: xy}
      - {kind: load, name: push, where: top, value: [0 N, 0 N, -1 kN], over_time: ramp}
      - {kind: contact, name: joint, where: [top, tibia], how: tied}
      - {kind: feature, name: own, some_tool: {feature: load/spring}}
    some_tool: {solver: fast}
outputs: {values: [movement, stress], every: 0.25 s, some_tool: [own value]}
)";

/// A project with two parts, their meshes, and two regions, and one study in it.
struct Folder {
    files::ScratchFolder scratch;
    fs::path path = scratch.path() / "studies" / "press.yaml";
    Surroundings project;

    explicit Folder(const std::string& old = "", const std::string& now = "") {
        project.folder = scratch.path();
        add("part-1", "part", "femur", "");
        add("part-2", "part", "tibia", "");
        add("mesh-1", "mesh", "femur mesh", "part-1");
        add("mesh-2", "mesh", "tibia mesh", "part-2");
        add("region-1", "region", "low", "part-1");
        add("region-2", "region", "top", "part-1");
        fs::create_directories(path.parent_path());
        auto text = kStudy;
        const auto place = text.find(old);
        REQUIRE(place != std::string::npos);
        REQUIRE(files::write_safely(path, text.replace(place, old.size(), now)).ok());
    }
    void add(const std::string& id, const std::string& kind, const std::string& name,
             const std::string& parent) {
        Item item;
        item.id = id;
        item.kind = kind;
        item.name = name;
        item.parent = parent;
        item.file = kind + "s/" + id + ".vtu";
        item.settings = {{"units", "m"}};
        fs::create_directories((project.folder / item.file).parent_path());
        REQUIRE(files::write_safely(project.folder / item.file, "x").ok());
        project.items.push_back(item);
    }
    [[nodiscard]] Reading read() const {
        auto reading = read_study(path, project);
        if (!reading) FAIL(reading.problem().text);
        return std::move(reading.value());
    }
    /// Texts of all problems in one.
    [[nodiscard]] std::string problems() const {
        std::string all;
        for (const auto& one : read().problems) all += one.field + ": " + one.text + "\n";
        return all;
    }
};

}  // namespace

TEST_CASE("a study with several parts is read in our words and in SI units", "[validation][setup]") {
    const Folder folder;
    CHECK(folder.problems() == "");
    const auto reading = folder.read();
    REQUIRE(reading.study.setup);
    const auto& setup = *reading.study.setup;
    REQUIRE(setup.parts.size() == 2);
    CHECK(setup.parts[0].mesh == "mesh-1");
    CHECK(setup.parts[0].material == "bone");
    CHECK(setup.parts[1].rigid);
    CHECK(setup.materials[0].values.at("density") == Catch::Approx(1900.0));
    CHECK(setup.materials[0].values.at("youngs_modulus") == 19.9e9);
    CHECK_FALSE(setup.materials[0].values.contains("viscosity"));
    CHECK(setup.materials[0].tools["some_tool"]["type"] == "own material");
    CHECK(setup.curves[0].points[1] == std::array{0.5, 1.0});
    REQUIRE(setup.steps.size() == 1);
    const auto& step = setup.steps[0];
    CHECK(step.steps == 5);
    CHECK(step.tools["some_tool"]["solver"] == "fast");
    CHECK(step.conditions[0].axes == "xy");
    CHECK(step.conditions[1].value == std::vector{0.0, 0.0, -1000.0});
    CHECK(step.conditions[1].over_time == "ramp");
    CHECK(step.conditions[2].how == "tied");
    CHECK(step.conditions[2].where == std::vector<std::string>{"top", "tibia"});
    CHECK(step.conditions[3].tools["some_tool"]["feature"] == "load/spring");
    REQUIRE(setup.regions.size() == 2);
    CHECK(setup.regions[1].name == "top");
    CHECK(setup.regions[1].part == "part-1");
}

TEST_CASE("times to save follow the study, and the end is always one", "[validation][setup]") {
    const auto times = [](const std::string& when) {
        const auto reading = Folder("every: 0.25 s", when).read();
        return reading.study.setup->wanted_times();
    };
    CHECK_THAT(times("every: 0.25 s"), Approx(std::vector{0.25, 0.5, 0.75, 1.0}));
    CHECK_THAT(times("every: 0.1 s"), Approx(std::vector{0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9, 1.0}));
    CHECK_THAT(times("every: 0.4 s"), Approx(std::vector{0.4, 0.8, 1.0}));
    CHECK_THAT(times("every: 5 s"), Approx(std::vector{1.0}));
    CHECK_THAT(times("at: [100 ms, 0.7 s]"), Approx(std::vector{0.1, 0.7, 1.0}));
    CHECK_THAT(times("at: [0.7 s, 1 s]"), Approx(std::vector{0.7, 1.0}));
    CHECK(times("every_steps: 3").empty());
}

TEST_CASE("mistakes in a study with several parts are named at their place", "[validation][setup]") {
    const auto [old, now, text] = GENERATE(table<std::string, std::string, std::string>({
        {"item: femur", "item: femr", "femr"},
        {"item: tibia", "item: femur", "is there twice"},
        {"material: bone", "material: bon", "There is no material \"bon\""},
        {", material: bone", "", "has no material"},
        {"where: low", "where: lwo", "There is no region \"lwo\""},
        {"where: [top, tibia]", "where: top", "between two regions"},
        {"where: low, ", "", "where"},
        {"over_time: ramp", "over_time: rmp", "There is no curve \"rmp\""},
        {"[500 ms, 1]", "[2 s, 1]", "do not rise"},
        {"[500 ms, 1]", "[500 ms]", "not a pair"},
        {"[500 ms, 1]", "[500 mm, 1]", "points"},
        {"-1 kN", "-1 kPa", "value"},
        {"-1 kN]", "-1 kN, 3 N]", "value"},
        {"kind: hold", "kind: glue", "kind"},
        {"name: push", "name: hold", "two conditions"},
        {", some_tool: {feature: load/spring}", "", "needs the section of a tool"},
        {"every: 0.25 s", "at: [0.5 s, 0.2 s]", "do not rise"},
        {"every: 0.25 s", "at: [3 s]", "after the end"},
        {"every: 0.25 s", "every: 0.25 s, every_steps: 2", "every_steps"},
        {"every: 0.25 s", "every: 1 ns", "more than 100,000"},
        {"end_time: 1 s", "steady: true", "No time passes"},
        {"some_tool: {solver: fast}", "endtime: 3", "not known here"},
        {"poisson_ratio: 0.3", "poisson_ratio: 0.7", "poisson_ratio"},
    }));
    CAPTURE(old, now);
    CHECK_THAT(Folder(old, now).problems(), ContainsSubstring(text));
}

TEST_CASE("a region of a part that is not in the study is refused", "[validation][setup]") {
    Folder folder;
    folder.project.items[5].parent = "part-9";
    CHECK_THAT(folder.problems(), ContainsSubstring("not in this study"));
}

TEST_CASE("a part without a mesh that fits is refused", "[validation][setup]") {
    Folder folder;
    folder.project.items[2].state = "out_of_date";
    const auto problems = folder.read().problems;
    REQUIRE(problems.size() == 1);
    CHECK(problems[0].code == "E-MESH");
}

TEST_CASE("a solver can add a kind of condition, with a value of its own", "[validation][setup]") {
    REQUIRE_FALSE(add_condition_kind({"test_wind", "speed", 1, "Only for this test"}));
    CHECK_FALSE(add_condition_kind({"test_wind", "speed", 1, "Again"}));
    CHECK(add_condition_kind({"test_wind", "force", 1, "Another value"}));
    const Folder folder("{kind: hold, name: hold, where: low, axes: xy}",
                        "{kind: test_wind, name: wind, where: low, value: 36 km/h}");
    CHECK(folder.problems() == "");
    const auto reading = folder.read();
    const auto& value = reading.study.setup->steps[0].conditions[0].value;
    REQUIRE(value.size() == 1);
    CHECK(std::abs(value[0] - 10.0) < 1e-9);
}
