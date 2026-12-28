#include <format>

#include "core/commands/closest.hpp"
#include "core/files/yaml.hpp"
#include "core/pictures/picture.hpp"

namespace matrix::pictures {
namespace {

struct Known {
    const char* name;
    Look look;
};
/// Chosen for looks. Not measured. The colours are shares of light, not numbers of a screen.
const std::vector<Known>& library() {
    static const std::vector<Known> all{
        {"plain", {.colour = {0.6, 0.6, 0.6}}},
        {"bone", {.colour = {0.77, 0.69, 0.52}, .roughness = 0.45}},
        {"skin", {.colour = {0.65, 0.35, 0.24}, .roughness = 0.45, .coat = 0.1}},
        {"muscle", {.colour = {0.42, 0.06, 0.05}, .roughness = 0.35, .coat = 0.4}},
        {"tendon", {.colour = {0.75, 0.68, 0.6}, .roughness = 0.35, .coat = 0.2}},
        {"cartilage", {.colour = {0.6, 0.7, 0.75}, .roughness = 0.25, .coat = 0.3}},
        {"rubber", {.colour = {0.05, 0.05, 0.05}, .roughness = 0.8}},
        {"plastic", {.colour = {0.7, 0.7, 0.72}, .roughness = 0.3}},
        {"metal", {.colour = {0.56, 0.57, 0.58}, .roughness = 0.25, .metal = 1.0}},
        {"copper", {.colour = {0.93, 0.62, 0.52}, .roughness = 0.2, .metal = 1.0}},
        {"glass", {.colour = {1, 1, 1}, .roughness = 0.0, .clear = 1.0, .refraction = 1.5}},
    };
    return all;
}

}  // namespace

std::vector<std::string> look_names() {
    std::vector<std::string> names;
    for (const auto& known : library()) names.emplace_back(known.name);
    return names;
}

Outcome<Look> find_look(const std::string& name) {
    for (const auto& known : library()) {
        if (name == known.name) return known.look;
    }
    return Problem{"E-NOTFOUND",
                   std::format("There is no look \"{}\"{}", name, did_you_mean(name, look_names())),
                   "Use one of the library, or a material with optical values"};
}

Outcome<Look> read_look(const Json& optical, const std::string& name) {
    Look look;
    const auto wrong = [&](const std::string& field) {
        return Problem{"E-CONFIG", std::format("optical.{} of {} is not possible", field, name),
                       "Give a number from 0 to 1. refraction is from 1 to 4, and colour has three numbers"};
    };
    if (!optical.is_object()) return wrong("");
    for (const auto& [field, given] : optical.items()) {
        const Json& value = given.is_object() && given.contains("value") ? given["value"] : given;
        const auto inside = [](const Json& one, double low, double high) {
            return one.is_number() && one.get<double>() >= low && one.get<double>() <= high;
        };
        double* one = field == "roughness"    ? &look.roughness
                      : field == "metal"      ? &look.metal
                      : field == "clear"      ? &look.clear
                      : field == "refraction" ? &look.refraction
                      : field == "coat"       ? &look.coat
                                              : nullptr;
        if (one != nullptr) {
            const bool bends = field == "refraction";
            if (!inside(value, bends ? 1 : 0, bends ? 4 : 1)) return wrong(field);
            *one = value.get<double>();
        } else if (field == "colour") {
            if (!value.is_array() || value.size() != 3) return wrong(field);
            for (std::size_t i = 0; i < 3; ++i) {
                if (!inside(value[i], 0, 1)) return wrong(field);
                look.colour[i] = value[i].get<double>();
            }
        } else if (field == "own" && given.is_object()) {
            look.own = given;
        } else {
            return wrong(field);
        }
    }
    return look;
}

}  // namespace matrix::pictures
