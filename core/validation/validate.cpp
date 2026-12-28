#include <algorithm>
#include <format>

#include "core/validation/block.hpp"

namespace matrix::validation {

void validate_study(const Study& study, Block& step, bool has_activation) {
    const auto& conditions = study.conditions;
    const auto note = [&](std::string text, std::string fix, bool stops = true) {
        step.note_at_name("conditions", std::move(text), std::move(fix), stops);
    };
    if (std::ranges::all_of(conditions, [](const auto& one) { return one.kind == "load"; })) {
        // The study may hold it in the words of the solver.
        note("Nothing holds the part", "Add a hold", !study.raw.contains("Boundary"));
    }
    const bool pushed = std::ranges::any_of(conditions, [](const auto& one) {
        return std::ranges::any_of(one.value, [](double x) { return x != 0.0; });
    });
    if (study.is_active() && !has_activation) {
        note("Nothing makes the muscle active, so it rests",
             "Add an activation, such as {kind: activation, value: 1}", false);
    } else if (study.activation == 0.0 && !pushed) {
        note("Nothing acts on the part, so nothing will happen", "Add a load, a move, or an activation",
             false);
    }

    const auto shares_of = [&](const std::string& name) {
        return std::ranges::find(study.regions, name, [](const auto& region) { return region.first; });
    };
    for (auto a = conditions.begin(); a != conditions.end(); ++a) {
        for (auto b = std::next(a); b != conditions.end(); ++b) {
            const auto first = shares_of(a->where), second = shares_of(b->where);
            if (a->kind == "load" || b->kind == "load" || first == study.regions.end() ||
                second == study.regions.end()) {
                continue;
            }
            const auto [low, high] = first->second;
            const auto [other_low, other_high] = second->second;
            if (std::max(low, other_low) <= std::min(high, other_high)) {
                note(std::format("\"{}\" and \"{}\" share points, and both are held or moved", a->where,
                                 b->where),
                     "Choose regions that do not touch");
            }
        }
    }
}

Json as_json(const Mistake& mistake) {
    return {{"code", mistake.code},   {"text", mistake.text},
            {"fix", mistake.fix},     {"line", mistake.line > 0 ? Json(mistake.line) : Json()},
            {"field", mistake.field}, {"level", mistake.stops ? "stop" : "warn"}};
}

Mistake mistake_from_json(const Json& mistake) {
    const auto& line = mistake.at("line");
    return {{mistake.at("code"), mistake.at("text"), mistake.at("fix")},
            line.is_null() ? 0 : line.get<int>(),
            mistake.at("field"),
            mistake.at("level") == "stop"};
}

std::string as_text(const Mistake& mistake) {
    const auto place = mistake.line > 0 ? std::format("line {}, {}: ", mistake.line, mistake.field) : "";
    return std::format("{}{}. {}", place, mistake.text, mistake.fix);
}

Json as_json(const Reading& reading) {
    const auto& study = reading.study;
    Json regions = Json::object(), values = Json::object(), conditions = Json::array(),
         problems = Json::array();
    for (const auto& [name, shares] : study.regions) regions[name] = shares;
    for (const auto& [name, value] : study.values) {
        values[name] = {{"si", value.si},
                        {"text", value.text},
                        {"source", value.source},
                        {"uncertainty", value.uncertainty}};
    }
    for (const auto& one : study.conditions) {
        conditions.push_back({{"kind", one.kind}, {"where", one.where}, {"value", one.value}});
    }
    for (const auto& problem : reading.problems) problems.push_back(as_json(problem));
    const bool has_fibres = !study.fibres_start.empty();
    Json all{{"study",
              {{"name", study.name},
               {"description", study.description},
               {"part", study.part},
               {"shape", study.shape.string()},
               {"units", study.units},
               {"credit", study.credit},
               {"mesher", study.mesher},
               {"size_m", study.size_m},
               {"max_change_m", study.max_change_m},
               {"mesh_file", study.mesh_file.string()},
               {"allow_holes", study.allow_holes},
               {"regions", regions},
               {"material", study.material},
               {"models", study.models},
               {"values", values},
               {"valid_strain", study.valid_strain ? Json(*study.valid_strain) : Json()},
               {"fibres", has_fibres ? Json{study.fibres_start, study.fibres_end} : Json()},
               {"step", study.step},
               {"solver", study.solver},
               {"conditions", conditions},
               {"activation", study.activation},
               {"steps", study.steps},
               {"raw", study.raw},
               {"cores", study.cores},
               {"time_s", study.time_s}}},
             {"problems", problems},
             {"defaults", reading.defaults}};
    // Only when they are used, so that settings.yaml of an older study stays the same.
    if (study.save.is_set()) {
        all["study"]["save"] = {{"every_steps", study.save.every_steps},
                                {"every_s", study.save.every_s},
                                {"at_s", study.save.at_s}};
    }
    if (study.setup) all["study"]["setup"] = as_json(*study.setup);
    if (!study.mesher_own.empty()) all["study"]["mesher_own"] = study.mesher_own;
    all["study"]["has_setup"] = study.setup.has_value();
    all["study"]["end_s"] = study.setup ? study.setup->end_s() : 1.0;
    return all;
}

Json items_as_json(const std::vector<Item>& items) {
    Json list = Json::array();
    for (const auto& item : items) {
        list.push_back({{"id", item.id},
                        {"kind", item.kind},
                        {"name", item.name},
                        {"file", item.file},
                        {"parent", item.parent},
                        {"state", item.state},
                        {"settings", item.settings}});
    }
    return list;
}

std::vector<Item> items_from_json(const Json& items) {
    std::vector<Item> list;
    for (const auto& one : items) {
        Item item;
        item.id = one.at("id");
        item.kind = one.at("kind");
        item.name = one.at("name");
        item.file = one.at("file");
        item.parent = one.value("parent", "");
        item.state = one.value("state", "");
        item.settings = one.at("settings");
        list.push_back(std::move(item));
    }
    return list;
}

}  // namespace matrix::validation
