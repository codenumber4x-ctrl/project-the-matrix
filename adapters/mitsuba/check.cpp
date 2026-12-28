#include <format>

#include "adapters/catalogue/catalogue.hpp"
#include "adapters/mitsuba/adapter.hpp"

namespace matrix::mitsuba {
namespace {

/// Looks through one part and the parts inside it. `kind` is what stands at this place, or empty.
void check_part(const adapters::Catalogue& all, const Json& part, const std::string& kind,
                const std::string& type, const std::string& place, std::vector<Problem>& found) {
    const std::string name =
        part.contains("type") && part["type"].is_string() ? part["type"].get<std::string>() : type;
    if (name.empty() || name == "rgb" || name == "ref" || name == "scene") return;
    const auto feature = adapters::find_feature(all, kind.empty() ? name : kind + "/" + name);
    if (!feature) {
        found.push_back({feature.problem().code, std::format("{}: {}", place, feature.problem().text),
                         feature.problem().fix});
        return;
    }
    Json settings = Json::object();
    for (const auto& [key, value] : part.items()) {
        if (value.is_object() && value.contains("type")) {
            check_part(all, value, "", "", place + "." + key, found);  // a part may have any name
        } else if (key != "type" && !(value.is_object() && value.contains("transform"))) {
            settings[key] = value;
        }
    }
    if (const auto problem = adapters::check_values(feature.value(), settings)) {
        found.push_back({problem->code, std::format("{}: {}", place, problem->text), problem->fix});
    }
}

}  // namespace

std::vector<Problem> check_own(const pictures::Setup& setup, const std::vector<pictures::Look>& looks) {
    std::vector<std::tuple<Json, std::string, std::string, std::string>> parts;
    const auto add = [&](const Json& own, const char* kind, const char* type, const std::string& place) {
        if (own.contains("mitsuba")) parts.emplace_back(own["mitsuba"], kind, type, place);
    };
    const auto& lens = setup.camera;
    add(lens.own, "camera",
        lens.kind == "parallel" ? "orthographic"
        : lens.f_number > 0     ? "thinlens"
                                : "perspective",
        "camera.own");
    for (const auto& light : setup.lights) {
        const auto& kind = light.kind;
        add(light.own, kind == "area" ? "" : "light",
            kind == "sky"     ? "constant"
            : kind == "sun"   ? "directional"
            : kind == "area"  ? "rectangle"
            : kind == "point" ? "point"
                              : "envmap",
            "lights.own");
    }
    for (const auto& look : looks) add(look.own, "material", "principled", "optical.own");
    if (const auto own = setup.own.find("mitsuba"); own != setup.own.end()) {
        const std::pair<const char*, const char*> kinds[] = {
            {"integrator", "path"}, {"film", "hdrfilm"}, {"sampler", "independent"}};
        for (const auto& [kind, type] : kinds) {
            if (own->contains(kind))
                parts.emplace_back((*own)[kind], kind, type, std::string("own.mitsuba.") + kind);
        }
        for (const auto& [name, part] : own->items()) {
            if (name == "scene" && part.is_object()) {
                for (const auto& [key, one] : part.items())
                    parts.emplace_back(one, "", "", "own.mitsuba.scene." + key);
            } else if (name != "integrator" && name != "film" && name != "sampler") {
                return {{"E-CONFIG", std::format("own.mitsuba.{} has no meaning", name),
                         "Use integrator, film, sampler, or scene"}};
            }
        }
    }
    std::vector<Problem> found;
    if (parts.empty()) return found;
    const auto all = adapters::catalogue_of(*make_adapter());
    if (!all) return {all.problem()};
    for (const auto& [part, kind, type, place] : parts) {
        if (part.is_object()) {
            check_part(*all.value(), part, kind, type, place, found);
        } else {
            found.push_back({"E-CONFIG", place + " is not a block of settings", "Write it as name: value"});
        }
    }
    return found;
}

}  // namespace matrix::mitsuba
