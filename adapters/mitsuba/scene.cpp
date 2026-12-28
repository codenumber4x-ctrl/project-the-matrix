#include <cmath>
#include <numbers>

#include "adapters/mitsuba/adapter.hpp"

namespace matrix::mitsuba {
namespace {

using pictures::Light;
using pictures::Look;

const std::string kName = "mitsuba";
constexpr double kPi = std::numbers::pi;

Json rgb(const std::array<double, 3>& colour, double factor = 1.0) {
    return {{"type", "rgb"}, {"value", {colour[0] * factor, colour[1] * factor, colour[2] * factor}}};
}

Json look_at(const pictures::Point& from, const pictures::Point& to, const pictures::Point& up) {
    return {{"look_at", {{"origin", from}, {"target", to}, {"up", up}}}};
}

/// Settings of the user win. One that names another type of part stands for the whole part.
Json with_own(Json part, const Json& own) {
    const auto found = own.find(kName);
    if (found == own.end() || !found->is_object()) return part;
    if (found->contains("type") && (*found)["type"] != part["type"]) return *found;
    part.update(*found);
    return part;
}

Json material(const Look& look, bool coloured_points) {
    const Json colour =
        coloured_points ? Json{{"type", "mesh_attribute"}, {"name", "vertex_color"}} : rgb(look.colour);
    if (look.clear >= 1 && look.roughness <= 0 && !coloured_points) {
        return with_own(
            {{"type", "dielectric"}, {"int_ior", look.refraction}, {"specular_transmittance", colour}},
            look.own);
    }
    return with_own({{"type", "principled"},
                     {"base_color", colour},
                     {"roughness", std::max(look.roughness, 0.01)},
                     {"metallic", look.metal},
                     {"spec_trans", look.clear},
                     {"eta", std::max(look.refraction, 1.001)},
                     {"clearcoat", look.coat}},
                    look.own);
}

/// Strength 1 gives a white surface that faces the light the brightness 1.
Json light_part(const Light& light, const pictures::Point& middle) {
    if (light.kind == "sky") return {{"type", "constant"}, {"radiance", rgb(light.colour, light.strength)}};
    if (light.kind == "surroundings") {
        return {{"type", "envmap"},
                {"filename", light.file},
                {"scale", light.strength},
                {"to_world", {{"transform", Json::array({{{"rotate", {1, 0, 0, 90}}}})}}}};
    }
    if (light.kind == "sun") {
        return {{"type", "directional"},
                {"irradiance", rgb(light.colour, kPi * light.strength)},
                {"direction", -1.0 * light.from}};
    }
    if (light.kind == "point") {
        return {{"type", "point"},
                {"position", *light.place},
                {"intensity", rgb(light.colour, kPi * light.strength)}};
    }
    const auto target = light.look_at.value_or(middle);
    const auto way = target - *light.place;
    const bool upright = std::hypot(way[0], way[1]) < 1e-9 * std::abs(way[2]);
    const Json steps = Json::array(
        {{{"scale", {light.size_m / 2, light.size_m / 2, 1}}},
         look_at(*light.place, target, upright ? pictures::Point{{0, 1, 0}} : pictures::Point{{0, 0, 1}})});
    return {{"type", "rectangle"},
            {"to_world", {{"transform", steps}}},
            {"emitter",
             {{"type", "area"},
              {"radiance", rgb(light.colour, kPi * light.strength / (light.size_m * light.size_m))}}}};
}

Json camera(const pictures::Setup& setup, const pictures::Stand& stand, const Json& own) {
    const auto& lens = setup.camera;
    Json steps = Json::array({look_at(stand.place, stand.look_at, stand.up)});
    Json part;
    if (lens.kind == "parallel") {
        const double half = stand.height_m / 2;
        steps.insert(
            steps.begin(),
            Json{{"scale", {half * setup.width / setup.height, half * setup.width / setup.height, 1}}});
        part = {{"type", "orthographic"}};
    } else {
        const double angle = 2 * std::atan(lens.film_width_m / lens.focal_length_m / 2) * 180 / kPi;
        part = {{"type", "perspective"}, {"fov", angle}, {"fov_axis", "x"}};
        if (lens.f_number > 0) {
            part["type"] = "thinlens";
            part["aperture_radius"] = lens.focal_length_m / lens.f_number / 2;
            part["focus_distance"] =
                lens.focus_m > 0 ? lens.focus_m : geometry::length(stand.look_at - stand.place);
        }
    }
    part["near_clip"] = 1e-3;
    part["far_clip"] = 1e4;
    part["to_world"] = {{"transform", steps}};
    part = with_own(std::move(part), lens.own);
    if (!part.contains("to_world")) part["to_world"] = {{"transform", steps}};
    Json film{{"type", "hdrfilm"}}, sampler{{"type", "independent"}};
    if (own.contains("film")) film = with_own(film, {{kName, own["film"]}});
    if (own.contains("sampler")) sampler = with_own(sampler, {{kName, own["sampler"]}});
    film["width"] = setup.width;
    film["height"] = setup.height;
    sampler["sample_count"] = setup.rays;
    part["film"] = film;
    part["sampler"] = sampler;
    return part;
}

/// Names in a scene of Mitsuba may not hold a dot.
std::string id(const std::string& what, std::size_t number) {
    return what + "_" + std::to_string(number + 1);
}

/// Settings of the whole project, as KIND/TYPE.SETTING. What a camera or material says already stays.
void fill_in(Json& part, const Json& settings) {
    if (!part.is_object()) return;
    if (const auto type = part.find("type"); type != part.end() && type->is_string()) {
        const std::string mark = "/" + type->get<std::string>() + ".";
        for (const auto& [name, value] : settings.items()) {
            const auto at = name.find(mark);
            if (at == std::string::npos) continue;
            const auto setting = name.substr(at + mark.size());
            if (!part.contains(setting)) part[setting] = value;
        }
    }
    for (auto& [name, inner] : part.items()) fill_in(inner, settings);
}

}  // namespace

Json convert_scene(const adapters::RenderOrder& order, const adapters::RenderMoment& moment) {
    const auto& setup = order.setup;
    const Json own = setup.own.value(kName, Json::object());
    Json scene{{"type", "scene"}};
    scene["integrator"] =
        with_own({{"type", "path"}, {"max_depth", setup.bounces + 1}},
                 own.contains("integrator") ? Json{{kName, own["integrator"]}} : Json::object());
    scene["camera"] = camera(setup, moment.camera, own);
    for (std::size_t i = 0; i < setup.lights.size(); ++i) {
        scene[id("light", i)] =
            with_own(light_part(setup.lights[i], moment.camera.look_at), setup.lights[i].own);
    }
    for (std::size_t i = 0; i < moment.parts.size(); ++i) {
        const auto& part = moment.parts[i];
        scene[id("part", i)] = {{"type", "ply"},
                                {"filename", part.shape.string()},
                                {"bsdf", material(part.look, part.coloured_points)}};
    }
    for (const auto& [name, extra] : own.value("scene", Json::object()).items()) scene[name] = extra;
    fill_in(scene, order.settings);
    return scene;
}

}  // namespace matrix::mitsuba
