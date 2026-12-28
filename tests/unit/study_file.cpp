#include <algorithm>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <functional>

#include "core/files/scratch.hpp"
#include "core/validation/schema.hpp"
#include "core/validation/study.hpp"
#include "tests/anatomy.hpp"

namespace fs = std::filesystem;
using namespace matrix;
using namespace matrix::validation;
using Catch::Matchers::ContainsSubstring;

namespace {

/// Adapters offer their tools when the program starts. A unit test has no adapters.
const bool offered = [] {
    offer_tool(ToolJob::kMesher, "ftetwild");
    offer_tool(ToolJob::kSolver, "febio");
    return true;
}();

/// An example study with one piece of its text replaced, in a folder of its own.
struct File {
    files::ScratchFolder folder;
    fs::path path = folder.path() / "study.yaml";

    explicit File(const std::string& example, const std::string& old = "", const std::string& now = "") {
        ::setenv("MATRIX_ANATOMY", tests::anatomy_folder().c_str(), 1);
        auto text =
            files::read_all(fs::path(MATRIX_SOURCE_FOLDER) / "examples" / (example + ".yaml")).value();
        const auto place = text.find(old);
        REQUIRE(place != std::string::npos);
        write(text.replace(place, old.size(), now));
    }
    void write(const std::string& text) const { REQUIRE(files::write_safely(path, text).ok()); }

    [[nodiscard]] Reading read(const Surroundings& project = {}) const {
        auto reading = read_study(path, project);
        if (!reading) FAIL(reading.problem().text);
        return std::move(reading.value());
    }
    /// The only problem.
    [[nodiscard]] Mistake mistake(const Surroundings& project = {}) const {
        const auto problems = read(project).problems;
        for (const auto& one : problems) INFO(one.field << ": " << one.text);
        REQUIRE(problems.size() == 1);
        return problems[0];
    }
};

const std::string kPart =
    "part:\n  name: femur\n  file: $MATRIX_ANATOMY/bodyparts3d/obj/FJ3365.obj\n  units: mm\n"
    "  credit: BodyParts3D, (c) The Database Center for Life Science licensed under CC Attribution 4.0 "
    "International\n";
const std::string kMesh = "mesh:\n  size: 6 mm\n  max_change: 0.5 mm\n";

/// A project with a bone and two meshes of the same name.
Surroundings project_with_items() {
    Item part{.id = "part-1",
              .kind = "part",
              .name = "right femur",
              .parent = "",
              .file = "FJ3365.obj",
              .state = "ok",
              .note = "",
              .tags = {}};
    part.settings = {{"units", "mm"}, {"source", "BodyParts3D"}, {"licence", "CC BY 4.0"}};
    auto mesh = part;
    mesh.id = "mesh-1";
    mesh.kind = "mesh";
    mesh.name = "coarse";
    auto other = mesh;
    other.id = "mesh-2";
    return {tests::anatomy_folder() / "bodyparts3d/obj", {part, mesh, other}};
}

const Json* field_in(const Json& block, const std::string& name) {
    for (const auto& field : block.at("fields")) {
        if (field.at("name") == name) return &field;
    }
    return nullptr;
}

void for_each_field(const Field& block, const std::function<void(const Field&)>& visit) {
    for (const auto& field : block.fields) {
        visit(field);
        for_each_field(field, visit);
    }
}

}  // namespace

TEST_CASE("a study is read in SI units", "[study]") {
    const auto reading = File("biceps-contraction").read();
    const auto& study = reading.study;
    CHECK(reading.problems.empty());
    CHECK(study.name == "biceps-contraction");
    CHECK(study.size_m == 0.005);
    CHECK(study.max_change_m == 0.0003);
    REQUIRE(study.regions.size() == 2);
    CHECK(study.regions[1] == std::pair(std::string("high_tendon"), std::array{0.72, 1.0}));
    CHECK(study.is_active());
    CHECK(study.values.at("active_stress").si == 171e3);
    CHECK(study.values.at("active_stress").uncertainty == "84 kPa");
    CHECK(study.fibres_start == "low_tendon");
    CHECK(study.conditions.size() == 2);
    CHECK(study.activation == 1.0);
    CHECK(study.time_s == 1200.0);
}

TEST_CASE("fields that are left out get their standard value, and are named", "[study]") {
    const auto reading = File("biceps-contraction",
                              "      force_length_width:\n        value: 0.45\n        source: "
                              "https://doi.org/10.1115/1.1531112, value as in OpenSim's Thelen2003Muscle\n",
                              "")
                             .read();
    CHECK(reading.problems.empty());
    CHECK(reading.study.values.at("force_length_width").si == 0.45);
    CHECK(reading.study.values.at("force_length_width").source == "default of the program");
    const auto& left_out = reading.defaults;
    CHECK(std::ranges::count(left_out, "material.mechanical.parameters.force_length_width") == 1);
    CHECK(std::ranges::count(left_out, "mesh.allow_holes") == 1);
    CHECK(std::ranges::count(left_out, "mesh.size") == 0);

    const auto bare = File("femur-stance", "resources:\n  cores: 2\n  time: 20 min\n", "").read();
    CHECK(bare.study.cores == 1);
    CHECK(bare.study.time_s == 3600.0);
}

TEST_CASE("a study names its part and mesh by item", "[study]") {
    const auto project = project_with_items();
    File file("femur-stance", kPart, "part: {item: right femur}\n");
    const auto reading = file.read(project);
    CHECK(reading.problems.empty());
    CHECK(reading.study.part == "right femur");
    CHECK(reading.study.shape == project.folder / "FJ3365.obj");
    CHECK(reading.study.units == "mm");
    CHECK(reading.study.credit == "BodyParts3D, CC BY 4.0");
    CHECK(File("femur-stance", kPart, "part: {item: part-1}\n").read(project).problems.empty());
    CHECK(File("femur-stance", kMesh, "mesh: {item: mesh-2}\n").read(project).study.mesh_file ==
          project.folder / "FJ3365.obj");

    CHECK(file.mistake().field == "part.item");  // no project is open
    const auto unknown = File("femur-stance", kPart, "part: {item: tibia}\n").mistake(project);
    CHECK(unknown.code == "E-NOTFOUND");
    CHECK_THAT(unknown.fix, ContainsSubstring("right femur"));
    const auto twice = File("femur-stance", kMesh, "mesh: {item: coarse}\n").mistake(project);
    CHECK_THAT(twice.text, ContainsSubstring("More than one"));
    CHECK_THAT(File("femur-stance", kPart, "part: {item: part-1, units: mm}\n").mistake(project).text,
               ContainsSubstring("does not go together with \"item\""));
    CHECK(File("femur-stance", kMesh, "mesh: {item: part-1}\n").mistake(project).code == "E-NOTFOUND");

    auto moved = project;
    moved.folder = file.folder.path();
    CHECK_THAT(file.mistake(moved).text, ContainsSubstring("is gone"));
}

TEST_CASE("fields that do not go together are refused", "[study]") {
    const File file("femur-stance", kMesh, "mesh:\n  file: study.yaml\n  size: 6 mm\n");
    const auto mistake = file.mistake();
    CHECK(mistake.field == "mesh.size");
    CHECK(mistake.line == 13);
}

TEST_CASE("allow_holes is yes or no", "[study]") {
    CHECK_FALSE(File("femur-stance").read().study.allow_holes);
    CHECK(File("femur-stance", kMesh, "mesh: {allow_holes: true}\n").read().study.allow_holes);
    CHECK(File("femur-stance", kMesh, "mesh: {allow_holes: maybe}\n").mistake().field == "mesh.allow_holes");
}

TEST_CASE("a field of another kind of condition is not known", "[study]") {
    const auto held = File("femur-stance", "where: knee", "where: knee, value: [0 m, 0 m, 0 m]").mistake();
    CHECK(held.field == "steps[1].conditions[1].value");
    CHECK_THAT(held.fix, ContainsSubstring("kind, where"));
    const auto muscle =
        File("femur-stance",
             "      poisson_ratio:", "      active_stress: {value: 1 kPa, source: me}\n      poisson_ratio:")
            .mistake();
    CHECK(muscle.field == "material.mechanical.parameters.active_stress");
}

TEST_CASE("files that are no study give one clear answer", "[study]") {
    const File file("femur-stance");
    file.write("");
    CHECK_THAT(file.mistake().text, ContainsSubstring("no fields"));
    file.write("[1, 2]");
    CHECK_THAT(file.mistake().text, ContainsSubstring("no fields"));
    file.write("format: 1\n---\nformat: 1\n");
    CHECK_THAT(file.mistake().text, ContainsSubstring("more than one document"));
    file.write("study: \xff\xfe\n");
    CHECK(read_study(file.path).problem().code == "E-READ");
    CHECK(read_study(file.folder.path()).problem().code == "E-READ");
}

TEST_CASE("items keep what a study needs on their way to the engine", "[study]") {
    const auto items = project_with_items().items;
    const auto back = items_from_json(Json::parse(items_as_json(items).dump()));
    REQUIRE(back.size() == items.size());
    CHECK(back[0].id == items[0].id);
    CHECK(back[0].name == items[0].name);
    CHECK(back[1].kind == "mesh");
    CHECK(back[2].file == items[2].file);
    CHECK(back[0].settings == items[0].settings);
}

TEST_CASE("parts in the words of the solver are kept as they are", "[study]") {
    const files::ScratchFolder place;
    const auto path = place.path() / "lift.yaml";
    const auto read = [&](const std::string& raw) {
        REQUIRE(files::write_safely(path, "study: lift\nsteps:\n  - id: a\n    solver: febio\n" + raw).ok());
        return read_study(path).value();
    };
    const auto kept = read("    raw: {Loads: {body_load: [{type: const, z: 9.8}, {type: \"7\"}]}}\n");
    CHECK(kept.study.raw ==
          Json{{"Loads", {{"body_load", {{{"type", "const"}, {"z", 9.8}}, {{"type", "7"}}}}}}});
    CHECK(read("").study.raw.is_null());
    const auto wrong = read("    raw: 5\n");
    CHECK(std::ranges::any_of(wrong.problems, [](const auto& one) { return one.field == "steps[1].raw"; }));
}

TEST_CASE("the schema describes every field for the forms", "[study]") {
    for_each_field(study_fields(), [](const Field& field) {
        INFO(field.name);
        CHECK_FALSE(field.help.empty());
        CHECK_FALSE((field.required && !field.standard.empty()));
        if (field.kind == "choice") CHECK_FALSE(field.choices.empty());
        if (!field.standard.empty() && !field.choices.empty()) {
            CHECK(std::ranges::count(field.choices, field.standard) == 1);
        }
        if (const auto* dimension = find_dimension(field.kind);
            dimension != nullptr && !field.standard.empty()) {
            CHECK(units::parse_quantity(field.standard, *dimension).ok());
        }
        const auto kinds = {"text", "path", "item", "choice", "whole", "flag", "table", "block", "list"};
        CHECK((find_dimension(field.kind) != nullptr || std::ranges::find(kinds, field.kind) != kinds.end()));
    });

    const auto schema = make_schema("study");
    REQUIRE(schema.ok());
    const auto* size = field_in(*field_in(schema.value(), "mesh"), "size");
    REQUIRE(size != nullptr);
    CHECK(size->at("kind") == "length");
    CHECK(size->at("dimension") == Json{1, 0, 0, 0, 0, 0, 0});
    CHECK(size->at("required") == false);
    CHECK(size->at("low") == 0.0);
    CHECK(size->at("unless") == Json{"item", "file"});
    const auto* time = field_in(*field_in(schema.value(), "resources"), "time");
    REQUIRE(time != nullptr);
    CHECK(time->at("standard") == "60 min");
    CHECK(make_schema("robot").problem().code == "E-INPUT");
}
