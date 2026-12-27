#include <charconv>
#include <cmath>
#include <format>
#include <numbers>
#include <optional>

#include "core/units/quantity.hpp"

namespace matrix::units {
namespace {

struct Known {
    std::string_view name;
    double factor;
    Dimension dimension;
    bool prefixes;  ///< may carry k, M, m, and so on
    double offset = 0.0;
};

constexpr Dimension kEnergy{{2, 1, -2, 0, 0, 0, 0}};
constexpr Dimension kPower{{2, 1, -3, 0, 0, 0, 0}};
constexpr Dimension kVoltage{{2, 1, -3, 0, -1, 0, 0}};

constexpr double kPound = 0.45359237;
constexpr double kGravity = 9.80665;

const Known kUnits[] = {
    {"m", 1.0, kLength, true},
    {"g", 1e-3, kMass, true},
    {"s", 1.0, kTime, true},
    {"K", 1.0, kTemperature, true},
    {"A", 1.0, {{0, 0, 0, 0, 1, 0, 0}}, true},
    {"mol", 1.0, {{0, 0, 0, 0, 0, 1, 0}}, true},
    {"cd", 1.0, {{0, 0, 0, 0, 0, 0, 1}}, true},
    {"N", 1.0, kForce, true},
    {"Pa", 1.0, kPressure, true},
    {"J", 1.0, kEnergy, true},
    {"W", 1.0, kPower, true},
    {"V", 1.0, kVoltage, true},
    {"Hz", 1.0, {{0, 0, -1, 0, 0, 0, 0}}, true},
    {"L", 1e-3, {{3, 0, 0, 0, 0, 0, 0}}, true},
    {"rad", 1.0, kNone, true},
    {"deg", std::numbers::pi / 180.0, kNone, false},
    {"%", 0.01, kNone, false},
    {"min", 60.0, kTime, false},
    {"h", 3600.0, kTime, false},
    {"in", 0.0254, kLength, false},
    {"inch", 0.0254, kLength, false},
    {"ft", 0.3048, kLength, false},
    {"lb", kPound, kMass, false},
    {"lbf", kPound * kGravity, kForce, false},
    {"psi", kPound * kGravity / (0.0254 * 0.0254), kPressure, false},
    {"bar", 1e5, kPressure, true},
    {"degC", 1.0, kTemperature, false, 273.15},
    {"degF", 5.0 / 9.0, kTemperature, false, 273.15 - 32.0 * 5.0 / 9.0},
};

struct Prefix {
    std::string_view name;
    double factor;
};
const Prefix kPrefixes[] = {{"G", 1e9},  {"M", 1e6},  {"k", 1e3},  {"d", 1e-1}, {"c", 1e-2},
                            {"m", 1e-3}, {"u", 1e-6}, {"µ", 1e-6}, {"n", 1e-9}, {"p", 1e-12}};

std::string_view trim(std::string_view text) {
    while (!text.empty() && text.front() == ' ') text.remove_prefix(1);
    while (!text.empty() && text.back() == ' ') text.remove_suffix(1);
    return text;
}

/// An exact name wins over a prefix, so "min" is a minute and "Pa" is not peta-ampere.
std::optional<Known> find_unit(std::string_view name) {
    for (const auto& unit : kUnits) {
        if (unit.name == name) return unit;
    }
    for (const auto& prefix : kPrefixes) {
        if (!name.starts_with(prefix.name)) continue;
        for (const auto& unit : kUnits) {
            if (!unit.prefixes || unit.name != name.substr(prefix.name.size())) continue;
            Known result = unit;
            result.factor *= prefix.factor;
            return result;
        }
    }
    return std::nullopt;
}

Problem unknown_unit(std::string_view text) {
    return {"E-UNIT", std::format("\"{}\" is not a known unit", text),
            "Use a unit such as mm, N, kPa, or kg/m^3"};
}

std::string name_of(const Unit& unit) { return unit.text.empty() ? "no unit" : unit.text; }

}  // namespace

Outcome<Unit> parse_unit(std::string_view text) {
    text = trim(text);
    Unit result;
    result.text = std::string(text);
    if (text.empty()) return result;

    int direction = 1;
    int count = 0;
    std::string_view rest = text;
    while (true) {
        const auto end = rest.find_first_of("*/");
        std::string_view factor = trim(rest.substr(0, end));
        int power = 1;
        if (const auto hat = factor.find('^'); hat != std::string_view::npos) {
            const auto digits = factor.substr(hat + 1);
            const auto [stop, error] = std::from_chars(digits.data(), digits.data() + digits.size(), power);
            if (error != std::errc{} || stop != digits.data() + digits.size() || std::abs(power) > 9) {
                return unknown_unit(text);
            }
            factor = factor.substr(0, hat);
        }
        const bool only_one = count == 0 && factor == "1" && end != std::string_view::npos;  // 1/s
        if (!only_one) {
            const auto unit = find_unit(factor);
            if (!unit) return unknown_unit(text);
            result.factor *= std::pow(unit->factor, direction * power);
            result.offset = unit->offset;
            for (std::size_t i = 0; i < 7; ++i) {
                result.dimension.powers[i] += direction * power * unit->dimension.powers[i];
            }
        }
        ++count;
        if (end == std::string_view::npos) break;
        direction = rest[end] == '/' ? -1 : 1;
        rest = rest.substr(end + 1);
    }
    // In W/(m^2 K) a degree is a difference, so the zero point plays no part.
    if (count > 1 || text.find('^') != std::string_view::npos) result.offset = 0.0;
    return result;
}

Outcome<Quantity> parse_quantity(std::string_view text, const Dimension& expected) {
    text = trim(text);
    std::string_view digits = text;
    if (digits.starts_with('+') && !digits.starts_with("+-")) digits.remove_prefix(1);
    double number = 0.0;
    const auto [stop, error] = std::from_chars(digits.data(), digits.data() + digits.size(), number);
    if (error != std::errc{} || !std::isfinite(number)) {
        return Problem{"E-INPUT", std::format("\"{}\" does not start with a number", text),
                       "Write a number and its unit"};
    }
    auto unit = parse_unit(digits.substr(static_cast<std::size_t>(stop - digits.data())));
    if (!unit) return unit.problem();
    if (unit.value().dimension != expected) {
        return Problem{"E-UNIT", std::format("The unit of \"{}\" is missing or does not fit here", text),
                       "Choose a unit of the right kind"};
    }
    return Quantity{number * unit.value().factor + unit.value().offset, unit.value()};
}

Outcome<double> convert(const Quantity& value, const Unit& unit) {
    if (value.unit.dimension != unit.dimension) {
        return Problem{"E-UNIT", std::format("{} cannot be shown in {}", name_of(value.unit), name_of(unit)),
                       "Choose a unit of the same kind"};
    }
    return (value.si - unit.offset) / unit.factor;
}

Outcome<Quantity> add(const Quantity& a, const Quantity& b) {
    if (a.unit.dimension != b.unit.dimension) {
        return Problem{"E-UNIT", std::format("{} and {} cannot be added", name_of(a.unit), name_of(b.unit)),
                       "Add values of the same kind"};
    }
    if (a.unit.offset != 0.0 && b.unit.offset != 0.0) {
        return Problem{
            "E-UNIT",
            std::format("Two temperatures in {} and {} cannot be added", name_of(a.unit), name_of(b.unit)),
            "Give the difference in K"};
    }
    return Quantity{a.si + b.si, a.unit};
}

}  // namespace matrix::units
