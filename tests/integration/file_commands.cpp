#include <algorithm>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <fstream>

#include "adapters/commands/all_commands.hpp"
#include "core/commands/session.hpp"
#include "core/files/fingerprint.hpp"
#include "core/files/scratch.hpp"
#include "core/geometry/mesh/store.hpp"
#include "core/geometry/single_file.hpp"
#include "tests/mesh_of.hpp"

namespace fs = std::filesystem;
using namespace matrix;
using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinRel;

namespace {

/// An open project in a folder of its own.
class Project {
  public:
    Project() {
        add_all_commands();
        const auto folder = scratch_.path() / "body.matrix";
        ::setenv("XDG_CONFIG_HOME", outside("config").c_str(), 1);  // not those of the user
        ::setenv("XDG_STATE_HOME", outside("state").c_str(), 1);
        run("NewProject", {{"path", folder.string()}, {"name", "body"}});
    }
    Json run(const std::string& name, Json inputs) {
        auto result = session.execute({name, std::move(inputs)}, &progress);
        if (!result) FAIL(name << ": " << result.problem().text << ". " << result.problem().fix);
        warnings = result.value().warnings;
        return result.value().value;
    }
    Problem refuse(const std::string& name, Json inputs) {
        const auto result = session.execute({name, std::move(inputs)}, &progress);
        REQUIRE_FALSE(result);
        CHECK_FALSE(result.problem().fix.empty());
        return result.problem();
    }
    Item item(const std::string& name) {
        const auto found = session.find(name);
        if (!found) FAIL(found.problem().text);
        return found.value();
    }
    [[nodiscard]] fs::path outside(const std::string& name) const { return scratch_.path() / name; }

    Session session{"test"};
    Progress progress;
    std::vector<Problem> warnings;

  private:
    files::ScratchFolder scratch_;
};

const Json kCoarse{{"size", "20 mm"}, {"max_change", "2 mm"}};
const Json kForMuscle{{"size", "12 mm"},
                      {"max_change", "0.8 mm"}};  // coarser ones lose too much of its volume

Json with(Json a, const Json& b) {
    a.update(b);
    return a;
}

std::string femur() { return tests::body_part_file("FJ3365").string(); }

}  // namespace

TEST_CASE("one bone is imported, meshed, and exported", "[commands][ftetwild]") {
    Project project;
    CHECK(project.refuse("ImportFile", {{"path", femur()}}).code == "E-UNIT");
    CHECK(project.session.items().empty());
    const auto before = files::fingerprint(femur()).value();
    project.run("ImportFile", {{"path", femur()}, {"units", "mm"}, {"kind", "bone"}, {"name", "femur"}});
    CHECK(files::fingerprint(femur()).value() == before);  // TST-GEO-103, the import part
    const auto part = project.item("femur");
    CHECK(part.kind == "part");
    CHECK(part.state == "ok");
    CHECK(part.settings["kind"] == "bone");
    CHECK(part.settings["units"] == "mm");
    CHECK(part.settings["fingerprint"] == before);
    CHECK(files::fingerprint(project.session.folder() / part.file).value() == before);
    const auto stated = tests::stated_by_makers("FJ3365");
    // The makers numbers for bones belong to a finer surface, see tests/verification/volumes.cpp.
    CHECK(std::abs(1e6 * part.settings["volume_m3"].get<double>() / stated.volume_cm3 - 1.0) < 0.01);

    // Part of TST-MESH-105: the stored mesh is used, and this is recorded.
    const auto first = project.run("GenerateMesh", with(kCoarse, {{"parts", "femur"}}));
    CHECK(first["meshes"][0]["from_cache"] == false);
    const auto mesh = project.item("femur mesh");
    CHECK(mesh.parent == part.id);
    CHECK_THAT(mesh.file, ContainsSubstring("cache/meshes/"));
    const auto stored = geometry::read_mesh(project.session.folder() / mesh.file, std::nullopt);
    REQUIRE(stored);
    CHECK(stored.value().tets.size() == mesh.settings["elements"].get<std::size_t>());
    const auto second = project.run("GenerateMesh", with(kCoarse, {{"parts", {part.id}}}));
    CHECK(second["meshes"][0]["from_cache"] == true);
    CHECK(second["meshes"][0]["item"] == mesh.id);
    CHECK(project.item("femur mesh").file == mesh.file);
    CHECK(project.item("femur mesh").settings == mesh.settings);  // the project file stays the same
    std::ofstream(project.session.folder() / mesh.file, std::ios::app) << "changed by hand";
    const auto third = project.run("GenerateMesh", with(kCoarse, {{"parts", "femur"}}));
    CHECK(third["meshes"][0]["from_cache"] == false);
    // A stored mesh from before such meshes were refused is not used either.
    auto facts_file = project.session.folder() / mesh.file;
    facts_file.replace_extension(".json");
    auto facts = Json::parse(files::read_all(facts_file).value());
    facts["facts"]["volume_change"] = -0.999;
    REQUIRE(files::write_safely(facts_file, facts.dump()));
    CHECK(project.run("GenerateMesh", with(kCoarse, {{"parts", "femur"}}))["meshes"][0]["from_cache"] ==
          false);
    const auto finer =
        project.run("GenerateMesh", {{"parts", "femur"}, {"size", "15 mm"}, {"max_change", "2 mm"}});
    CHECK(finer["meshes"][0]["from_cache"] == false);
    CHECK(finer["meshes"][0]["item"] == mesh.id);

    project.run("ExportItem",
                {{"item", "femur mesh"}, {"target", project.outside("out.inp").string()}, {"units", "mm"}});
    const auto out = geometry::read_mesh(project.outside("out.inp"), std::nullopt);
    REQUIRE(out);
    CHECK(out.value().tets.size() == project.item("femur mesh").settings["elements"].get<std::size_t>());
    // A format for solids takes the mesh of the part.
    CHECK(project.run("ExportItem",
                      {{"item", "femur"}, {"target", project.outside("out.vtu").string()}})["elements"] ==
          out.value().tets.size());
    project.run("ExportItem",
                {{"item", "femur"}, {"target", project.outside("out.stl").string()}, {"units", "mm"}});
    REQUIRE(project.warnings.size() == 1);
    CHECK_THAT(project.warnings[0].text, ContainsSubstring("Its numbers are in mm"));
    CHECK(project
              .refuse("ExportItem",
                      {{"item", "femur"}, {"target", (project.session.folder() / part.file).string()}})
              .code == "E-INPUT");

    CHECK(project.refuse("GenerateMesh", {{"parts", "femur"}, {"options", {{"no-such", "1"}}}}).code ==
          "E-INPUT");
    CHECK(project.refuse("GenerateMesh", {{"parts", "femur"}, {"mesher", "other"}}).code == "E-INPUT");
    CHECK(project.refuse("GenerateMesh", {{"parts", "tibia"}}).code == "E-NOTFOUND");
}

TEST_CASE("a folder with a list of its parts is one action", "[commands]") {
    Project project;
    const auto folder = project.outside("anatomy");
    fs::create_directories(folder);
    fs::copy_file(femur(), folder / "femur-r.obj");
    fs::copy_file(tests::body_part_file("FJ1478"), folder / "biceps-r.obj");
    REQUIRE(files::write_safely(folder / "broken.obj", "v 1 2\n"));
    REQUIRE(files::write_safely(folder / "readme.txt", "not a shape"));
    SECTION("with a list") {
        const Json parts{{"source", "BodyParts3D"},
                         {"licence", "CC BY 4.0"},
                         {"unit", "mm"},
                         {"parts",
                          {{{"id", "a"},
                            {"name", "Femur.r"},
                            {"kind", "bone"},
                            {"side", "right"},
                            {"file", "femur-r.obj"}},
                           {{"id", "b"},
                            {"name", "Biceps.r"},
                            {"kind", "muscle"},
                            {"side", "right"},
                            {"credit", "Another maker"},
                            {"file", "biceps-r.obj"}},
                           {{"id", "c"},
                            {"name", "Broken"},
                            {"kind", "bone"},
                            {"side", "left"},
                            {"file", "broken.obj"}}}}};
        REQUIRE(files::write_safely(folder / "parts.json", parts.dump()));
        const auto done = project.run("ImportFile", {{"path", folder.string()}});
        CHECK(done["items"].size() == 2);
        REQUIRE(done["failed"].size() == 1);
        CHECK(done["failed"][0]["code"] == "E-READ");
        const auto muscle = project.item("Biceps.r");
        CHECK(muscle.settings["kind"] == "muscle");
        CHECK(muscle.settings["licence"] == "CC BY 4.0");
        CHECK(muscle.settings["source"] == "Another maker");
        CHECK(project.item("Femur.r").settings["source"] == "BodyParts3D");
        CHECK(muscle.settings["pieces"] == 3);  // with two specks of the makers
        REQUIRE(project.session.undo());
        CHECK(project.session.items().empty());

        auto harmful = parts;
        harmful["parts"][0]["file"] = "../femur-r.obj";
        REQUIRE(files::write_safely(folder / "parts.json", harmful.dump()));
        CHECK(project.refuse("ImportFile", {{"path", folder.string()}}).code == "E-READ");
    }
    SECTION("without a list, and with several files") {
        CHECK(project.run("ImportFile", {{"path", folder.string()}, {"units", "mm"}})["items"].size() == 2);
        CHECK(project.item("femur-r").settings["kind"] == "other");
        CHECK(project
                  .run("ImportFile",
                       {{"path", {femur(), (folder / "biceps-r.obj").string()}}, {"units", "mm"}})["items"]
                  .size() == 2);
        CHECK(project.refuse("ImportFile", {{"path", (folder / "broken.obj").string()}, {"units", "mm"}})
                  .code == "E-READ");
    }
}

TEST_CASE("one part that fails does not stop the others, and a stop keeps the project",
          "[commands][ftetwild]") {
    // Another mesher needs one entry in the table. This one hands fTetWild's work on, but refuses muscles.
    static bool added = false;
    if (!added) {
        geometry::add_mesher(
            {"picky",
             "Picky",
             {},
             [](const geometry::Surface& s, const geometry::MeshOptions& o) -> Outcome<geometry::Mesh> {
                 if (geometry::piece_sizes_m(s).size() > 1)
                     return Problem{"E-MESH", "too many pieces", "Repair it"};
                 return geometry::find_mesher("ftetwild").value().mesh(s, o);
             }});
        added = true;
    }
    Project project;
    project.run("ImportFile", {{"path", femur()}, {"units", "mm"}, {"name", "femur"}});
    project.run("ImportFile",
                {{"path", tests::body_part_file("FJ1478").string()}, {"units", "mm"}, {"name", "biceps"}});
    std::vector<double> shares;
    project.progress.tell = [&](double share, const std::string&) { shares.push_back(share); };
    const auto done = project.run("GenerateMesh", with(kCoarse, {{"mesher", "picky"}, {"cores", 2}}));
    CHECK(done["meshes"].size() == 1);
    REQUIRE(done["failed"].size() == 1);
    CHECK(done["failed"][0]["item"] == project.item("biceps").id);
    CHECK(shares.back() == 1.0);
    CHECK(project.session.items().size() == 3);

    // A size may come from the parameters of the project.
    project.run("SetParameter", {{"name", "allowed"}, {"value", "2 mm"}});
    project.run(
        "GenerateMesh",
        {{"parts", "femur"}, {"mesher", "picky"}, {"size", "10 * allowed"}, {"max_change", "allowed"}});
    const auto by_formula = project.item("femur mesh").settings;
    CHECK_THAT(by_formula.at("size_m").get<double>(), WithinRel(0.02, 1e-12));
    CHECK_THAT(by_formula.at("max_change_m").get<double>(), WithinRel(0.002, 1e-12));

    // Repair makes the muscle fit, and marks nothing of the femur.
    const auto repaired = project.run("RepairGeometry", {{"parts", "biceps"}});
    CHECK(repaired["parts"][0]["changed"] == true);
    CHECK(project.item("biceps").settings["pieces"] == 1);
    CHECK(project.item("biceps").settings["units"] == "m");
    CHECK(project.item("femur mesh").state == "ok");
    CHECK(project.run("RepairGeometry", {{"parts", "femur"}})["parts"][0]["changed"] == false);
    CHECK(project.run("GenerateMesh", with(kForMuscle, {{"mesher", "picky"}}))["failed"].empty());

    project.progress.tell = [&](double, const std::string&) { project.progress.stop = true; };
    const auto count = project.session.items().size();
    const auto start = std::chrono::steady_clock::now();
    CHECK(project.refuse("GenerateMesh", {{"size", "1 mm"}, {"max_change", "0.1 mm"}}).code == "E-TOOL");
    CHECK(std::chrono::steady_clock::now() - start < std::chrono::seconds(20));
    CHECK(project.session.items().size() == count);
}

TEST_CASE("a changed original is read again, and its mesh is marked", "[commands][ftetwild]") {
    Project project;
    const auto source = project.outside("bone.obj");
    fs::copy_file(femur(), source);
    project.run("ImportFile",
                {{"path", source.string()}, {"units", "mm"}, {"kind", "bone"}, {"name", "leg"}});
    project.run("GenerateMesh", with(kCoarse, {{"parts", "leg"}}));
    const auto before = project.item("leg");
    CHECK(project.run("RefreshFile", {{"item", "leg"}})["changed"] == false);
    CHECK(project.item("leg mesh").state == "ok");

    fs::copy_file(tests::body_part_file("FJ3387"), source, fs::copy_options::overwrite_existing);
    CHECK(project.run("RefreshFile", {{"item", "leg"}})["changed"] == true);
    const auto after = project.item("leg");
    CHECK(after.id == before.id);
    CHECK(after.settings["kind"] == "bone");
    CHECK(after.file != before.file);
    CHECK(files::fingerprint(project.session.folder() / before.file).value() ==
          before.settings["fingerprint"].get<std::string>());  // undo needs it
    CHECK(project.item("leg mesh").state == "out_of_date");
    CHECK(project.refuse("MakeFibres", {{"muscle", "leg"}, {"start", "0:0.1"}, {"end", "0.9:1"}}).code ==
          "E-NOTFOUND");
    REQUIRE(project.session.undo());
    CHECK(project.item("leg").file == before.file);
    CHECK(project.item("leg mesh").state == "ok");
    fs::remove(source);
    CHECK(project.refuse("RefreshFile", {{"item", "leg"}}).code == "E-READ");
}

TEST_CASE("a mesh from elsewhere, meshed again, with fibres", "[commands][ftetwild]") {
    Project project;
    auto muscle = tests::mesh_of(tests::body_part("FJ1478"), 12.0, 1.0);
    geometry::Region low{.name = "low end", .tets = {}, .faces = {}, .points = {}};
    const auto box = geometry::find_problems(geometry::surface_of(muscle));
    for (std::size_t i = 0; i < muscle.points.size(); ++i) {
        if (muscle.points[i][2] < 0.8 * box.low[2] + 0.2 * box.high[2])
            low.points.push_back(static_cast<std::int32_t>(i));
    }
    muscle.regions = {low};
    const auto file = project.outside("muscle.feb");
    REQUIRE(geometry::export_mesh(muscle, file, {}));

    project.run("ImportFile",
                {{"path", file.string()}, {"kind", "muscle"}, {"name", "biceps"}});  // a part and its mesh
    CHECK(project.item("biceps mesh").settings["regions"] == Json::array({"low end"}));
    const auto fibres =
        project.run("MakeFibres", {{"muscle", "biceps"}, {"start", "low end"}, {"end", "0.8:1"}});
    CHECK(fibres["elements"] == muscle.tets.size());
    CHECK(fibres["mean_angle_rad"].get<double>() > 0.0);
    CHECK(fibres["mean_angle_rad"].get<double>() < 0.6);
    const auto text = files::read_all(project.session.folder() / fibres["file"].get<std::string>());
    REQUIRE(text);
    CHECK_THAT(text.value().substr(0, 2000), ContainsSubstring("Name=\"fibres\" NumberOfComponents=\"3\""));
    CHECK(project.refuse("MakeFibres", {{"muscle", "biceps"}, {"start", "nowhere"}, {"end", "0.8:1"}}).code ==
          "E-INPUT");

    project.run("MeshAgain", with(kForMuscle, {{"mesh", "biceps mesh"}}));
    CHECK(project.item("biceps mesh").settings["elements"].get<std::size_t>() != muscle.tets.size());
    CHECK(std::ranges::any_of(project.warnings,
                              [](const Problem& p) { return p.text.find("regions") != std::string::npos; }));

    const auto added = project.run("ImportMesh", {{"path", file.string()}, {"part", "biceps"}});
    CHECK(added["elements"] == muscle.tets.size());
    CHECK(project.warnings.empty());
    project.run("ImportFile", {{"path", femur()}, {"units", "mm"}, {"name", "femur"}});
    project.run("ImportMesh", {{"path", file.string()}, {"part", "femur"}});
    REQUIRE(project.warnings.size() == 1);
    CHECK_THAT(project.warnings[0].text, ContainsSubstring("but femur holds"));
    CHECK(project.refuse("ImportMesh", {{"path", femur()}, {"part", "femur"}, {"units", "mm"}}).code ==
          "E-READ");
}

TEST_CASE("a CAD file keeps its original beside the triangles", "[commands][opencascade]") {
    Project project;
    const auto file = project.outside("tibia.step");
    REQUIRE(geometry::export_shape(tests::body_part("FJ3387"), file, {}));
    project.run("ImportFile",
                {{"path", file.string()}, {"units", "mm"}, {"name", "tibia"}});  // the unit is not needed
    const auto part = project.item("tibia");
    CHECK(part.settings["format"] == "STEP");
    CHECK(
        files::fingerprint(project.session.folder() / part.settings["cad_file"].get<std::string>()).value() ==
        files::fingerprint(file).value());
    const auto surface = geometry::read_surface(project.session.folder() / part.file, std::nullopt);
    REQUIRE(surface);
    CHECK(surface.value().triangles.size() == tests::body_part("FJ3387").triangles.size());
    CHECK(project.run("RefreshFile", {{"item", "tibia"}})["changed"] == false);
}

TEST_CASE("single files need no project", "[commands][ftetwild]") {
    add_all_commands();
    Session session("test");
    const files::ScratchFolder folder;
    const auto run = [&](const std::string& name, const Json& inputs) {
        const auto result = session.execute({name, inputs});
        if (!result) FAIL(name << ": " << result.problem().text);
        return result.value().value;
    };
    const auto stl = (folder.path() / "femur.stl").string(), msh = (folder.path() / "femur.msh").string();
    CHECK(run("CheckFile", {{"source", femur()}, {"units", "mm"}})["closed"] == true);
    CHECK(run("ConvertFile",
              {{"source", femur()}, {"target", stl}, {"units", "mm"}, {"to_units", "mm"}})["unit"] == "mm");
    CHECK(
        run("RepairFile",
            {{"source", stl}, {"target", (folder.path() / "good.ply").string()}, {"units", "mm"}})["changes"]
            .empty());
    const auto made = run("MeshFile", with(kCoarse, {{"source", stl}, {"target", msh}, {"units", "mm"}}));
    CHECK(run("CheckFile", {{"source", msh}})["elements"] == made["elements"]);
    for (const auto* name :
         {"CheckFile", "MeshFile", "ConvertFile", "RepairFile", "ImportFile", "RefreshFile", "RepairGeometry",
          "GenerateMesh", "ImportMesh", "MeshAgain", "MakeFibres", "ExportItem"}) {
        const auto* info = find_command(name);
        REQUIRE(info != nullptr);
        CHECK_FALSE((info->help.empty() || info->label.empty() || info->command_line.empty() ||
                     info->python.empty()));
        for (const auto& input : info->inputs) CHECK_FALSE((input.help.empty() || input.kind.empty()));
    }
}
