#include <format>

#include "core/files/yaml.hpp"
#include "core/pictures/picture.hpp"
#include "core/validation/read_fields.hpp"

namespace matrix::pictures {
namespace {

using validation::Block;

std::optional<Point> point(Block& block, const char* name) {
    if (!block.has(name)) return std::nullopt;
    const auto row = block.row(name);
    return row ? std::optional(Point{{(*row)[0], (*row)[1], (*row)[2]}}) : std::nullopt;
}

Json own_of(Block& block) {
    auto own = block.has("own") ? block.table("own") : Json();
    return own.is_object() ? own : Json::object();
}

std::optional<double> number(Block& block, const char* name) {
    return block.has(name) ? std::optional(block.quantity(name)) : std::nullopt;
}

Camera read_camera(Block& block) {
    Camera camera;
    camera.kind = block.text("kind");
    camera.view = block.text("view");
    camera.place = point(block, "place");
    camera.look_at = point(block, "look_at");
    camera.up = point(block, "up").value_or(camera.up);
    if (geometry::length(camera.up) == 0) block.note("up", "This is no direction", "Use 0, 0, 1");
    camera.focal_length_m = block.quantity("focal_length");
    camera.film_width_m = block.quantity("film_width");
    camera.f_number = block.quantity("f_number");
    camera.focus_m = number(block, "focus").value_or(0.0);
    camera.height_m = number(block, "height").value_or(0.0);
    if (camera.place && camera.look_at && geometry::length(*camera.place - *camera.look_at) == 0) {
        block.note("look_at", "The camera stands at the place that it looks at", "Move one of them");
    }
    camera.own = own_of(block);
    block.finish();
    return camera;
}

Light read_light(Block& block) {
    Light light;
    light.kind = block.text("kind");
    light.strength = block.quantity("strength");
    if (const auto colour = point(block, "colour")) light.colour = *colour;
    light.from = point(block, "from").value_or(light.from);
    if (geometry::length(light.from) == 0)
        block.note("from", "This is no direction", "Use 0, 0, 1 for above");
    if (light.kind == "point" || light.kind == "area") {
        if (!block.has("place")) static_cast<void>(block.row("place"));  // notes that it is missing
        light.place = point(block, "place");
    }
    light.look_at = point(block, "look_at");
    if (light.kind == "area") light.size_m = block.quantity("size");
    if (light.kind == "surroundings") light.file = block.text("file");
    light.own = own_of(block);
    block.finish();
    return light;
}

void read_quality(Block& block, Setup& setup) {
    setup.width = block.whole("width");
    setup.height = block.whole("height");
    setup.rays = block.whole("rays");
    setup.bounces = block.whole("bounces");
    setup.seed = block.whole("seed");
    setup.exposure = block.quantity("exposure");
    block.finish();
}

}  // namespace

Outcome<Setup> read_setup(const std::string& text, const std::string& name) {
    const auto node = validation::read_fields(text, name);
    if (!node) return node.problem();
    validation::Findings found;
    Setup setup;
    Block top(found, node.value(), setup_fields(), "");
    static_cast<void>(top.text("format"));
    setup.name = top.text("name");
    setup.renderer = top.text("renderer");
    if (auto camera = top.block("camera")) setup.camera = read_camera(*camera);
    if (top.has("lights")) {
        for (auto& light : top.list("lights")) setup.lights.push_back(read_light(light));
    }
    if (top.has("parts")) {
        for (auto& part : top.list("parts")) {
            setup.parts.push_back({part.text("part"), part.text("look")});
            part.finish();
        }
    }
    if (auto quality = top.block("quality")) read_quality(*quality, setup);
    setup.own = own_of(top);
    top.finish();
    if (auto problem = validation::first_mistake(found.problems, name)) return *problem;
    return setup;
}

std::string new_setup(const std::string& name, const std::string& view) {
    return yaml::write(
        {{"format", 1},
         {"name", name},
         {"camera", {{"view", view}, {"focal_length", "50 mm"}}},
         {"lights", Json::array({{{"kind", "sky"}, {"strength", 0.4}},
                                 {{"kind", "sun"}, {"strength", 0.8}, {"from", {-0.5, -1, 1}}}})},
         {"quality", {{"width", 1280}, {"height", 720}, {"rays", 64}, {"exposure", 0}}}});
}

}  // namespace matrix::pictures
