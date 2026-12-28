#include "adapters/openfoam/flow_case.hpp"

#include <algorithm>
#include <cmath>
#include <format>
#include <limits>

#include "core/geometry/import/surface.hpp"

namespace matrix::openfoam {
namespace {

using validation::Mistake;
using validation::Setup;
using validation::SetupCondition;
using validation::Study;

const std::vector<std::string> kMotion{"speed", "flow_rate", "pressure", "still", "slip"};
const std::vector<std::string> kWarmth{"temperature", "heat_flux"};

bool holds(const std::vector<std::string>& list, const std::string& one) {
    return std::ranges::find(list, one) != list.end();
}

Mistake wrong(const std::string& field, const std::string& text, const std::string& fix) {
    Mistake mistake;
    mistake.code = "E-INPUT";
    mistake.text = text;
    mistake.fix = fix;
    mistake.field = field;
    return mistake;
}

std::vector<SetupCondition> all_conditions(const Setup& setup) {
    auto all = setup.conditions;
    if (!setup.steps.empty()) {
        const auto& more = setup.steps.front().conditions;
        all.insert(all.end(), more.begin(), more.end());
    }
    return all;
}

void check_place(const SetupCondition& one, const Setup& setup, std::vector<Mistake>& found) {
    if (!holds(kMotion, one.kind) && !holds(kWarmth, one.kind)) return;  // not one of ours
    for (const auto& name : one.where) {
        const auto side = std::ranges::find(setup.space->sides, name, &validation::SpaceSide::name);
        const auto kind = side == setup.space->sides.end() ? "part" : side->kind;
        const bool opening = kind == "inlet" || kind == "outlet" || kind == "open";
        const bool fits = one.kind == "temperature" || one.kind == "speed"    ? true
                          : one.kind == "flow_rate" || one.kind == "pressure" ? opening
                                                                              : !opening;
        if (kind == "symmetry") {
            found.push_back(wrong(
                "conditions", std::format("\"{}\" is a mirror, so {} cannot be given there", name, one.kind),
                "Remove the condition, or make the side a wall"));
        } else if (!fits) {
            found.push_back(
                wrong("conditions", std::format("{} cannot be given at \"{}\"", one.kind, name),
                      opening ? "Use speed, flow_rate, pressure, or temperature where the fluid passes"
                              : "Use speed, still, slip, temperature, or heat_flux on a wall or a part"));
        }
    }
}

void check_twice(const std::vector<SetupCondition>& all, std::vector<Mistake>& found) {
    for (std::size_t a = 0; a < all.size(); ++a) {
        for (std::size_t b = a + 1; b < all.size(); ++b) {
            for (const auto* group : {&kMotion, &kWarmth}) {
                if (!holds(*group, all[a].kind) || !holds(*group, all[b].kind)) continue;
                for (const auto& name : all[a].where) {
                    if (!holds(all[b].where, name)) continue;
                    found.push_back(wrong("conditions",
                                          std::format("{} and {} at \"{}\" contradict each other",
                                                      all[a].kind, all[b].kind, name),
                                          "Remove one of them"));
                }
            }
        }
    }
}

/// Without a cause, the fluid would only stand still.
bool moves(const SetupCondition& one) {
    const bool strong = std::ranges::any_of(one.value, [](double value) { return value != 0.0; });
    return !one.tools.empty() || holds(kWarmth, one.kind) ||
           (strong && (one.kind == "speed" || one.kind == "flow_rate" || one.kind == "pressure"));
}

void check_fluid(const Setup& setup, bool has_heat, std::vector<Mistake>& found) {
    const auto& name = setup.space->fluid;
    const auto fluid = std::ranges::find(setup.materials, name, &validation::SetupMaterial::name);
    if (fluid == setup.materials.end()) return;  // the reader of the study says so
    std::vector<std::string> needed{"density", "viscosity"};
    if (has_heat) needed.insert(needed.end(), {"heat_capacity", "conductivity"});
    for (const auto& value : needed) {
        const auto there = fluid->values.find(value);
        if (there != fluid->values.end() && there->second > 0.0) continue;
        found.push_back(wrong("materials." + name, std::format("The fluid \"{}\" needs a {}", name, value),
                              "Add it, with its unit and source"));
    }
}

void add_box_sides(FlowCase& flow) {
    for (const auto& side : flow.space.sides)
        flow.patches.push_back({side.name, "", word_of(side.name), side.kind});
}

Outcome<Skin> read_skin(const validation::SetupPart& part) {
    auto surface = geometry::read_surface(part.shape, std::nullopt);
    if (!surface) return surface.problem();
    return Skin{part.name, "", std::move(surface.value())};
}

validation::Box ends_of(const std::vector<Skin>& skins) {
    validation::Box box;
    box.low.fill(std::numeric_limits<double>::max());
    box.high.fill(std::numeric_limits<double>::lowest());
    for (const auto& skin : skins) {
        for (const auto& point : skin.surface.points) {
            for (std::size_t axis = 0; axis < 3; ++axis) {
                box.low[axis] = std::min(box.low[axis], point[axis]);
                box.high[axis] = std::max(box.high[axis], point[axis]);
            }
        }
    }
    return box;
}

/// Even moments need one stage. Others need one for each, because OpenFOAM knows only even ones.
std::vector<Stage> stages_of(const Setup& setup, const validation::SetupStep& step) {
    if (step.steady) {
        const double end = step.steps;
        return {{end, std::min<double>(end, std::max(1, setup.outputs.every_steps))}};
    }
    auto times = setup.wanted_times();
    if (times.empty()) {
        const double every = step.end_time_s * setup.outputs.every_steps / step.steps;
        for (int n = 1; n * every < step.end_time_s * (1 - 1e-9); ++n) times.push_back(n * every);
        times.push_back(step.end_time_s);
    }
    const double first = times.front();
    bool even = true;
    for (std::size_t n = 0; n < times.size(); ++n) {
        even = even && std::abs(times[n] - static_cast<double>(n + 1) * first) < 1e-6 * first;
    }
    if (even) return {{times.back(), first}};
    std::vector<Stage> stages;
    double from = 0.0;
    for (const double time : times) {
        stages.push_back({time, time - from});
        from = time;
    }
    return stages;
}

}  // namespace

std::string word_of(const std::string& name) {
    std::string word;
    for (const char c : name) {
        const bool good = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
        word += good || c == '_' || c == '-' ? c : '_';
    }
    if (word.empty() || (word[0] >= '0' && word[0] <= '9') || word[0] == '-') word = "part_" + word;
    return word;
}

std::string FlowCase::application() const {
    if (own.contains("application") && own["application"].is_string()) return own["application"];
    if (has_heat) return steady ? "buoyantBoussinesqSimpleFoam" : "buoyantBoussinesqPimpleFoam";
    return steady ? "simpleFoam" : "pimpleFoam";
}

double FlowCase::value(const std::string& name) const {
    const auto found = fluid.find(name);
    return found == fluid.end() ? 0.0 : found->second;
}

const SetupCondition* FlowCase::condition(const Patch& patch,
                                          std::initializer_list<const char*> kinds) const {
    const SetupCondition* found = nullptr;
    for (const auto& name : {patch.part, patch.name}) {  // what is said of a region wins over its part
        for (const auto& one : conditions) {
            if (std::ranges::find(kinds, one.kind) == kinds.end() || name.empty()) continue;
            if (holds(one.where, name)) found = &one;
        }
    }
    return found;
}

std::vector<Mistake> check_flow(const Study& study) {
    std::vector<Mistake> found;
    if (!study.setup || !study.setup->space) {
        return {wrong("space", "The study says nothing about the space that the fluid flows through",
                      "Add a space block, with the fluid and its box")};
    }
    const auto& setup = *study.setup;
    if (setup.steps.size() > 1) {
        found.push_back(wrong("steps", "Only one step of a flow can be solved so far", "Remove the others"));
    }
    if (setup.steps.empty()) return found;
    if (setup.parts.empty() && !setup.space->size_of_box_m)
        found.push_back(wrong("parts", "The study has no part", "Add one"));
    const bool has_heat = setup.steps.front().physics == kFlowHeat;
    const auto all = all_conditions(setup);
    for (const auto& one : all) {
        check_place(one, setup, found);
        if (holds(kWarmth, one.kind) && !has_heat) {
            found.push_back(wrong("conditions",
                                  std::format("{} is given, but no heat is calculated", one.kind),
                                  std::format("Write physics: {}, or remove it", kFlowHeat)));
        }
    }
    check_twice(all, found);
    check_fluid(setup, has_heat, found);
    if (std::ranges::none_of(all, moves)) {
        found.push_back(wrong("conditions", "Nothing makes the fluid move",
                              "Give a speed, a flow_rate, or a pressure at the inlet"));
    }
    return found;
}

double estimated_cells(const validation::FlowSpace& space, const validation::Box& box, double skin_m2) {
    double cells = 1.0;
    for (std::size_t axis = 0; axis < 3; ++axis) {
        cells *= std::max(1.0, (box.high[axis] - box.low[axis]) / space.size_m);
    }
    // Each finer level is about three cells thick
    for (int level = 1; level <= space.finer_at_parts; ++level) {
        const double side = space.size_m / std::pow(2.0, level);
        cells += 3.0 * skin_m2 / (side * side);
    }
    return cells;
}

Outcome<FlowCase> flow_case_of(const Study& study) {
    const auto& setup = *study.setup;
    const auto& step = setup.steps.front();
    FlowCase flow;
    flow.space = *setup.space;
    add_box_sides(flow);
    for (const auto& part : setup.parts) {
        auto skin = read_skin(part);
        if (!skin) return skin.problem();
        flow.skins.push_back(std::move(skin.value()));
    }
    for (const auto& skin : flow.skins) {
        auto word = word_of(skin.name);
        while (std::ranges::find(flow.patches, word, &Patch::word) != flow.patches.end()) word += "_";
        flow.patches.push_back({skin.name, skin.part, word, "part"});
    }
    const auto box = flow.space.around(ends_of(flow.skins));
    if (!box) return box.problem();
    flow.box = box.value();
    for (const auto& material : setup.materials) {
        if (material.name != flow.space.fluid) continue;
        flow.fluid = material.values;
        flow.own_fluid = material.tools.value("openfoam", Json::object());
    }
    flow.conditions = all_conditions(setup);
    flow.curves = setup.curves;
    flow.has_heat = step.physics == kFlowHeat;
    flow.steady = step.steady;
    flow.end_s = step.end_time_s;
    flow.steps = step.steps;
    flow.stages = stages_of(setup, step);
    flow.own = step.tools.value("openfoam", Json::object());
    flow.own_outputs = setup.outputs.tools.value("openfoam", Json::object());
    return flow;
}

}  // namespace matrix::openfoam
