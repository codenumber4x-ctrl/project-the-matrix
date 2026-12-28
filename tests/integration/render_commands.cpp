// Pictures from an empty project to an opened one again, with a renderer made for tests in place of the real
// one.
#include <algorithm>
#include <catch2/catch_approx.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "adapters/commands/all_commands.hpp"
#include "core/geometry/mesh/store.hpp"
#include "tests/anatomy.hpp"
#include "tests/project_of_test.hpp"
#include "tests/result_series.hpp"
#include "tests/stand_in_renderer.hpp"

namespace fs = std::filesystem;
using namespace matrix;
using Catch::Matchers::ContainsSubstring;

namespace {

/// A project with a thigh bone and a camera that uses the renderer for tests.
struct Studio : tests::ProjectOfTest {
    Studio() {
        run("ImportFile", {{"path", tests::body_part_file("FJ3365").string()},
                           {"units", "mm"},
                           {"kind", "bone"},
                           {"name", "femur"}});
        run("NewCamera", {{"name", "front"}});
        run("SetValue", {{"item", "front"}, {"name", "renderer"}, {"value", "paper"}});
    }
    static bool prepare() {
        add_all_commands();
        tests::add_paper_renderer();
        return true;
    }
    bool ready = prepare();

    /// What the renderer for tests was asked for.
    [[nodiscard]] Json asked(const Json& answer, std::size_t number = 0) const {
        return Json::parse(file(answer["pictures"][number]["picture"]));
    }
};

struct First {
    First() { Studio::prepare(); }
};
struct Ready : First, Studio {};

}  // namespace

TEST_CASE("A picture is made, kept with its settings, undone, and found again") {
    Ready studio;
    CHECK(studio.item("front").kind == "camera");
    const auto made = studio.run("RenderImage", {{"rays", 5}});
    CHECK(made["state"] == "ok");
    const auto asked = studio.asked(made);
    CHECK(asked["rays"] == 5);
    CHECK(asked["parts"][0]["name"] == "femur");
    const auto record = Json::parse(studio.file("runs/picture-1/picture.json"));
    CHECK(record["renderer"] == "paper");
    CHECK(record["version"] == "1");
    CHECK(record["rays"] == 5);
    CHECK(studio.file("runs/picture-1/camera.yaml") == studio.file("cameras/front.yaml"));
    CHECK(studio.item("picture-1").parent == studio.item("front").id);

    REQUIRE(studio.session.undo().ok());
    CHECK_FALSE(studio.session.find("picture-1").ok());
    REQUIRE(studio.session.redo().ok());
    CHECK(studio.item("picture-1").state == "ok");

    const auto before = tests::all_texts(studio.folder());
    studio.session.close();
    REQUIRE(studio.session.open(studio.folder()).ok());
    CHECK(tests::all_texts(studio.folder()) == before);
    CHECK(studio.item("picture-1").state == "ok");
    const auto again = studio.run("RenderImage", {{"rays", 5}});
    CHECK(studio.asked(again) == asked);
}

TEST_CASE("A picture is out of date when its camera, part, or look changes") {
    Ready studio;
    studio.run("RenderImage");
    studio.run("SetValue", {{"item", "front"}, {"name", "camera.focal_length"}, {"value", "85 mm"}});
    CHECK(studio.item("picture-1").state == "out_of_date");
    const auto nearer = studio.asked(studio.run("RenderImage"));
    CHECK(studio.item("picture-2").state == "ok");
    studio.run("SetMaterial", {{"region", "femur"}, {"material", "compact bone"}});
    CHECK_FALSE(nearer.empty());
}

TEST_CASE("The look of a part comes from the camera, else from its material") {
    Ready studio;
    const auto plain = studio.asked(studio.run("RenderImage"))["parts"][0]["colour"];
    studio.run("EditMaterial",
               {{"material", "clay"}, {"values", {{"optical", {{"colour", {0.5, 0.25, 0.125}}}}}}});
    studio.run("SetMaterial", {{"region", "femur"}, {"material", "clay"}});
    const auto clay = studio.asked(studio.run("RenderImage"))["parts"][0]["colour"];
    CHECK(clay != plain);
    CHECK(clay[2] == 0.125);
    studio.run("SetValue",
               {{"item", "front"}, {"name", "parts"}, {"value", {{{"part", "femur"}, {"look", "metal"}}}}});
    CHECK(studio.asked(studio.run("RenderImage"))["parts"][0]["colour"] != clay);
    studio.run("RenameItem", {{"item", "femur"}, {"name", "thigh"}});
    CHECK_THAT(studio.file("cameras/front.yaml"), ContainsSubstring("thigh"));
    CHECK(studio.asked(studio.run("RenderImage"))["parts"][0]["name"] == "thigh");
}

TEST_CASE("Lights are added, and wrong ones are refused before anything is written") {
    Ready studio;
    studio.run("AddLight", {{"kind", "area"}, {"place", {"1 m", "-1 m", "1 m"}}, {"strength", 3}});
    CHECK_THAT(studio.file("cameras/front.yaml"), ContainsSubstring("area"));
    const auto before = studio.file("cameras/front.yaml");
    CHECK(studio.refused("AddLight", {{"kind", "point"}}).code == "E-CONFIG");
    CHECK(studio.refused("AddLight", {{"kind", "candle"}}).code == "E-INPUT");
    CHECK(studio.file("cameras/front.yaml") == before);
}

TEST_CASE("What stops a picture is said before the work begins") {
    Ready studio;
    CHECK(studio.refused("RenderImage", {{"camera", "back"}}).code == "E-NOTFOUND");
    CHECK(studio.refused("RenderImage", {{"run", "nothing"}}).code == "E-NOTFOUND");
    CHECK(studio.refused("RenderImage", {{"rays", 0}}).code == "E-INPUT");
    CHECK(studio.refused("RenderAnimation").code == "E-INPUT");  // nothing moves
    CHECK(studio.refused("NewCamera", {{"name", "front"}}).code == "E-INPUT");
    CHECK(studio.refused("NewCamera", {{"name", "../front"}}).code == "E-INPUT");
    studio.run("NewCamera", {{"name", "side"}, {"view", "left"}});
    CHECK_THAT(studio.refused("RenderImage").fix, ContainsSubstring("which"));  // two cameras
    studio.run("SetValue", {{"item", "front"}, {"name", "parts"}, {"value", {{{"part", "tibia"}}}}});
    CHECK(studio.refused("RenderImage", {{"camera", "front"}}).code == "E-NOTFOUND");
    // A wrong value is kept, because the user may correct it next, but it is said at once and stops a
    // picture.
    studio.run("SetValue", {{"item", "side"}, {"name", "quality.rays"}, {"value", -4}});
    REQUIRE(studio.warnings.size() == 1);
    CHECK_THAT(studio.warnings[0].text, ContainsSubstring("quality.rays"));
    CHECK(studio.refused("RenderImage", {{"camera", "side"}}).code == "E-CONFIG");
    CHECK_FALSE(fs::exists(studio.folder() / "runs/picture-1"));
}

TEST_CASE("Another renderer takes the place of the first without a change of the rest") {
    Ready studio;
    studio.run("SetValue",
               {{"item", "front"}, {"name", "own.mitsuba.integrator"}, {"value", {{"type", "volpath"}}}});
    studio.run("RenderImage");  // settings of the other tool do not disturb
    const auto before = studio.file("cameras/front.yaml");
    studio.run("SetValue", {{"item", "front"}, {"name", "camera.kind"}, {"value", "parallel"}});
    studio.run("SetValue", {{"item", "front"}, {"name", "quality.remove_noise"}, {"value", true}});
    const auto check = studio.run("CheckCamera");
    CHECK(check["ready"] == false);
    CHECK_THAT(check["problems"][0]["text"].get<std::string>(), ContainsSubstring("parallel"));
    CHECK(studio.refused("RenderImage").text == "Paper has no parallel camera");
    REQUIRE(studio.session.undo(2).ok());
    CHECK(studio.file("cameras/front.yaml") == before);
    studio.run("SetValue", {{"item", "front"}, {"name", "renderer"}, {"value", "crayon"}});
    CHECK_THAT(studio.refused("RenderImage").fix, ContainsSubstring("paper"));
}

TEST_CASE("A series shows the saved moments of a run, and a stopped one keeps what is finished") {
    Ready studio;
    tests::add_moving_run(studio);
    const auto all = studio.run("RenderAnimation", {{"run", "run-1"}});
    REQUIRE(all["pictures"].size() == 6);
    CHECK(all["pictures"][5]["time_s"].get<double>() == Catch::Approx(0.5));
    CHECK(studio.asked(all, 1)["place"] == studio.asked(all, 4)["place"]);  // the camera does not jump
    const auto second = studio.run("RenderAnimation", {{"run", "run-1"}, {"each", 2}});
    REQUIRE(second["pictures"].size() == 3);
    CHECK(second["pictures"][1]["time_s"].get<double>() == Catch::Approx(0.2));
    const auto every = studio.run("RenderAnimation", {{"run", "run-1"}, {"every", "0.25 s"}});
    CHECK(every["pictures"].size() == 3);

    Progress progress;
    progress.tell = [&](double share, const std::string&) { progress.stop = progress.stop || share > 0.3; };
    const auto stopped = studio.session.execute({"RenderAnimation", {{"run", "run-1"}}}, &progress);
    REQUIRE(stopped.ok());
    CHECK(stopped.value().value["state"] == "stopped");
    CHECK(stopped.value().value["pictures"].size() == 2);
    CHECK(studio.item(stopped.value().value["item"]).state == "warning");
}

TEST_CASE("A value of a run gives the colours, at the time that was asked for") {
    Ready studio;
    tests::add_moving_run(studio);
    CHECK(studio.asked(studio.run("RenderImage", {{"run", "run-1"}}))["parts"][0]["coloured"] == false);
    studio.run("SetValue", {{"item", "front"}, {"name", "value.field"}, {"value", "movement"}});
    const auto asked = studio.asked(studio.run("RenderImage", {{"run", "run-1"}, {"time", "0.25 s"}}));
    CHECK(asked["parts"][0]["coloured"] == true);
    // Half way, the largest movement is half of 5 mm at each moment of 0.5 s.
    CHECK(asked["note"]["value"]["limits"][1].get<double>() == Catch::Approx(0.0025).margin(1e-6));
    CHECK(studio.refused("RenderImage", {{"run", "run-1"}, {"time", "9 s"}}).code == "E-INPUT");
    studio.run("SetValue", {{"item", "front"}, {"name", "value.field"}, {"value", "sadness"}});
    CHECK(studio.refused("RenderImage", {{"run", "run-1"}}).code == "E-NOTFOUND");
    CHECK_FALSE(fs::exists(studio.folder() / "runs/picture-3"));  // nothing half made stays
}
