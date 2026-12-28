#include "core/materials/material.hpp"

#include <format>
#include <optional>

#include "core/files/yaml.hpp"
#include "core/project/parameters.hpp"
#include "core/units/expression.hpp"

namespace matrix::materials {
namespace {

constexpr units::Dimension kConductivity{{1, 1, -3, -1, 0, 0, 0}};
constexpr units::Dimension kHeatCapacity{{2, 0, -2, -1, 0, 0, 0}};

struct Known {
    const char* place;
    units::Dimension dimension;
    const char* physics;  ///< that cannot do without it, or empty
};
const Known kKnown[] = {{"density", units::kDensity, "structure"},
                        {"mechanical.parameters.youngs_modulus", units::kPressure, "structure"},
                        {"mechanical.parameters.poisson_ratio", units::kNone, "structure"},
                        {"mechanical.parameters.active_stress", units::kPressure, "active_muscle"},
                        {"thermal.conductivity", kConductivity, "heat"},
                        {"thermal.heat_capacity", kHeatCapacity, "heat"}};

/// A value stands alone, or beside its source.
const Json* value_at(const Json& material, const char* place) {
    const Json* found = yaml::find(material, yaml::parse_path(place).value());
    if (found != nullptr && found->is_object()) found = yaml::find(*found, {"value"});
    return found == nullptr || found->is_null() || *found == "missing" ? nullptr : found;
}

}  // namespace

std::vector<std::string> missing_for(const Json& material, const std::string& physics) {
    std::vector<std::string> missing;
    for (const auto& known : kKnown) {
        if (physics == known.physics && value_at(material, known.place) == nullptr)
            missing.emplace_back(known.place);
    }
    return missing;
}

std::vector<Problem> check_material(const Json& material, const Json& parameters) {
    std::vector<Problem> problems;
    for (const auto& known : kKnown) {
        const Json* value = value_at(material, known.place);
        if (value == nullptr) continue;
        const std::string text = value->is_string() ? value->get<std::string>() : value->dump();
        const auto found = project::evaluate(text, parameters);
        if (!found) {
            problems.push_back({found.problem().code,
                                std::format("{}: {}", known.place, found.problem().text),
                                found.problem().fix});
        } else if (found.value().unit.dimension != known.dimension) {
            problems.push_back(
                {"E-UNIT", std::format("{} cannot be \"{}\"", known.place, text),
                 known.dimension == units::kNone
                     ? "Give a number without a unit"
                     : std::format("Give it in a unit such as {}", units::si_unit(known.dimension))});
        }
        const Json* entry = yaml::find(material, yaml::parse_path(known.place).value());
        if (!entry->is_object() || !entry->contains("source")) {
            problems.push_back(
                {"E-CHECK", std::format("{} has no source", known.place), "Say where the value is from"});
        }
    }
    return problems;
}

}  // namespace matrix::materials
