// The description of a picture: what is refused and where, where the camera stands, and which moments it
// takes.
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include "core/pictures/picture.hpp"

using namespace matrix;
using namespace matrix::pictures;
using Catch::Approx;

namespace {

const std::string kStart = "format: 1\nname: front\n";

Setup setup_of(const std::string& more) {
    auto setup = read_setup(kStart + more, "cameras/front.yaml");
    if (!setup) FAIL(setup.problem().text);
    return setup.value();
}

}  // namespace

TEST_CASE("A new camera can be read, and its standards are those of the schema") {
    for (const char* view : {"front", "back", "left", "right", "above", "below", "corner"}) {
        const auto setup = read_setup(new_setup("front", view), "cameras/front.yaml");
        REQUIRE(setup.ok());
        CHECK(setup.value().camera.view == view);
        CHECK(setup.value().lights.size() == 2);
    }
    const auto setup = setup_of("");
    CHECK(setup.camera.focal_length_m == Approx(0.05));
    CHECK(setup.width == 1280);
    CHECK(setup.renderer.empty());
}

TEST_CASE("Every value of a camera is read in SI units") {
    const auto setup = setup_of(R"(renderer: paper
camera: {kind: parallel, place: [1 m, 200 cm, 3000 mm], look_at: [0 m, 0 m, 0 m], up: [0, 1, 0], height: 30 cm}
lights:
  - {kind: area, place: [1 m, 1 m, 1 m], size: 20 cm, strength: 2, colour: [1, 0.5, 0]}
  - {kind: surroundings, file: sky.exr}
parts:
  - {part: femur, look: bone}
value: {field: stress, part: xx, smallest: -1, largest: 5, moved: 3}
quality: {width: 64, height: 32, rays: 7, bounces: 2, seed: 9, exposure: -1, remove_noise: true}
series: {from: 10 ms, to: 1 s, every: 0.1 s}
own: {paper: {ink: blue}}
)");
    CHECK(setup.renderer == "paper");
    CHECK((*setup.camera.place)[1] == Approx(2.0));
    CHECK(setup.camera.height_m == Approx(0.3));
    CHECK(setup.lights[0].size_m == Approx(0.2));
    CHECK(setup.lights[0].colour[1] == Approx(0.5));
    CHECK(setup.lights[1].file == "sky.exr");
    CHECK(setup.parts[0].look == "bone");
    CHECK((*setup.value.limits)[0] == Approx(-1));
    CHECK(setup.rays == 7);
    CHECK(setup.remove_noise);
    CHECK(setup.series.from_s == Approx(0.01));
    CHECK(setup.own["paper"]["ink"] == "blue");
}

TEST_CASE("A wrong camera is refused with its line and field") {
    const auto [text, field] = GENERATE(table<std::string, std::string>({
        {"camera: {focal_length: 50}\n", "camera.focal_length"},
        {"camera: {focal_length: 50 kg}\n", "camera.focal_length"},
        {"camera: {place: [1 m, 2 m]}\n", "camera.place"},
        {"camera: {up: [0, 0, 0]}\n", "camera.up"},
        {"camera: {place: [1 m, 0 m, 0 m], look_at: [1 m, 0 m, 0 m]}\n", "camera.look_at"},
        {"camera: {focus_length: 50 mm}\n", "camera.focus_length"},
        {"lights: [{kind: lamp}]\n", "lights[1].kind"},
        {"lights: [{kind: point}]\n", "lights[1].place"},
        {"lights: [{kind: sun, from: [0, 0, 0]}]\n", "lights[1].from"},
        {"quality: {rays: 0}\n", "quality.rays"},
        {"quality: {width: 1e9}\n", "quality.width"},
        {"value: {field: stress, smallest: 1}\n", "value.smallest"},
        {"series: {from: 2 s, to: 1 s}\n", "series.to"},
        {"camera: {path: [{time: 1 s, place: [0 m, 0 m, 1 m], look_at: [0 m, 0 m, 0 m]}, "
         "{time: 1 s, place: [0 m, 0 m, 1 m], look_at: [0 m, 0 m, 0 m]}]}\n",
         "camera.path[2].time"},
        {"painter: me\n", "painter"},
    }));
    CAPTURE(text);
    const auto setup = read_setup(kStart + text, "front.yaml");
    REQUIRE_FALSE(setup.ok());
    CAPTURE(setup.problem().text);
    CHECK(setup.problem().text.find("line 3") != std::string::npos);
    CHECK(setup.problem().text.find(field + ":") != std::string::npos);
    CHECK_FALSE(setup.problem().fix.empty());
}

TEST_CASE("A file that is no camera is refused") {
    for (const char* text : {"", "- a\n", "name: [", "just words"}) CHECK_FALSE(read_setup(text, "x").ok());
}

TEST_CASE("Without a place, the camera sees all parts from its side") {
    const Extent extent{.low = {{-1, -2, 0}}, .high = {{1, 2, 4}}};
    const auto front = stand_of(setup_of("camera: {view: front}\n"), extent, 0);
    CHECK(front.look_at[2] == Approx(2));
    CHECK(front.place[1] < -2);
    // A longer lens has to stand farther away.
    const auto far = stand_of(setup_of("camera: {view: front, focal_length: 100 mm}\n"), extent, 0);
    CHECK(far.place[1] < front.place[1]);
    // From above, z cannot be up in the picture.
    const auto above = stand_of(setup_of("camera: {view: above}\n"), extent, 0);
    CHECK(geometry::length(geometry::cross(above.up, above.place - above.look_at)) > 0.1);
}

TEST_CASE("A camera moves evenly along its path, and stays at its ends") {
    const auto setup = setup_of(
        "camera: {path: [{time: 1 s, place: [0 m, 0 m, 0 m], look_at: [0 m, 1 m, 0 m]}, "
        "{time: 3 s, place: [4 m, 0 m, 0 m], look_at: [4 m, 1 m, 0 m]}]}\nseries: {every: 0.5 s}\n");
    CHECK(stand_of(setup, {}, 0).place[0] == Approx(0));
    CHECK(stand_of(setup, {}, 1.5).place[0] == Approx(1));
    CHECK(stand_of(setup, {}, 9).place[0] == Approx(4));
    CHECK(moments_of(setup, {}).value() == std::vector{1.0, 1.5, 2.0, 2.5, 3.0});
}

TEST_CASE("A series takes the moments that were asked for") {
    const std::vector<double> saved{0, 0.1, 0.2, 0.3, 0.4, 0.5};
    CHECK(moments_of(setup_of(""), saved).value() == saved);
    CHECK(moments_of(setup_of("series: {each: 2}\n"), saved).value() == std::vector{0.0, 0.2, 0.4});
    CHECK(moments_of(setup_of("series: {from: 0.1 s, to: 0.3 s}\n"), saved).value() ==
          std::vector{0.1, 0.2, 0.3});
    const auto every = moments_of(setup_of("series: {every: 0.1 s}\n"), {0, 0.5}).value();
    REQUIRE(every.size() == 6);
    CHECK(every.back() == Approx(0.5));
    CHECK(moments_of(setup_of("series: {from: 7 s}\n"), saved).problem().code == "E-INPUT");
    CHECK(moments_of(setup_of(""), {}).problem().code == "E-INPUT");
}

TEST_CASE("Looks come from the library or from the values of a material") {
    for (const auto& name : look_names()) CHECK(find_look(name).ok());
    CHECK(find_look("bones").problem().text.find("bone") != std::string::npos);
    const auto look = read_look(
        {{"colour", {0.1, 0.2, 0.3}}, {"roughness", {{"value", 0.7}, {"source", "guess"}}}}, "mine");
    REQUIRE(look.ok());
    CHECK(look.value().colour[2] == Approx(0.3));
    CHECK(look.value().roughness == Approx(0.7));
    for (const Json& wrong :
         {Json{{"colour", {1, 2, 3}}}, Json{{"roughness", 2}}, Json{{"shine", 1}}, Json("red")}) {
        CHECK(read_look(wrong, "mine").problem().code == "E-CONFIG");
    }
}
