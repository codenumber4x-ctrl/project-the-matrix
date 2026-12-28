#include "core/units/expression.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <format>
#include <numbers>
#include <utility>

#include "core/files/contains.hpp"

namespace matrix::units {
namespace {

constexpr int kDeepest = 100;  // brackets within brackets. More is a damaged text

struct Named {
    std::string_view name;
    Dimension dimension;
    std::string_view unit;
};
const Named kDimensions[] = {{"length", kLength, "m"},
                             {"mass", kMass, "kg"},
                             {"time", kTime, "s"},
                             {"temperature", kTemperature, "K"},
                             {"force", kForce, "N"},
                             {"pressure", kPressure, "Pa"},
                             {"density", kDensity, "kg/m^3"},
                             {"torque", {{2, 1, -2, 0, 0, 0, 0}}, "N*m"},
                             {"power", {{2, 1, -3, 0, 0, 0, 0}}, "W"},
                             {"speed", {{1, 0, -1, 0, 0, 0, 0}}, "m/s"},
                             {"area", {{2, 0, 0, 0, 0, 0, 0}}, "m^2"},
                             {"volume", {{3, 0, 0, 0, 0, 0, 0}}, "m^3"}};

constexpr std::string_view kFunctions[] = {"sqrt", "abs", "min", "max", "sin", "cos", "tan", "exp", "log"};

bool is_digit(char c) { return c >= '0' && c <= '9'; }
bool is_letter(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' ||
           static_cast<unsigned char>(c) >= 0x80;
}

/// A value of the formula. The unit is always the SI one, and `offset` marks a temperature in degC or degF,
/// which cannot be multiplied.
Quantity plain(double si, const Dimension& dimension) {
    return {si, {1.0, 0.0, dimension, si_unit(dimension)}};
}

Problem no_formula(std::string_view text) {
    return {"E-INPUT", std::format("\"{}\" is not a value or a formula", text),
            "Write a number with its unit, such as 20 N, or a formula, such as 2 * hand_load"};
}

std::string readable_signs(std::string_view text) {
    std::string result(text);
    for (const auto& [sign, word] : {std::pair{"²", "^2"}, {"³", "^3"}, {"·", "*"}, {"×", "*"}, {"−", "-"}}) {
        for (auto at = result.find(sign); at != std::string::npos; at = result.find(sign)) {
            result.replace(at, std::string_view(sign).size(), word);
        }
    }
    return result;
}

class Reader {
  public:
    Reader(std::string_view text, const Lookup& value_of) : text_(text), rest_(text), value_of_(value_of) {}

    Quantity all() {
        const auto result = sum();
        skip();
        if (!rest_.empty()) fail();
        return result;
    }

    /// Every word that is no unit and no function, in order.
    std::vector<std::string> names() {
        std::vector<std::string> found;
        while (!rest_.empty()) {
            if (is_digit(rest_.front())) {
                double skipped = 0.0;
                const auto* stop = std::from_chars(rest_.data(), rest_.data() + rest_.size(), skipped).ptr;
                rest_.remove_prefix(static_cast<std::size_t>(stop - rest_.data()));
                continue;
            }
            if (!is_letter(rest_.front())) {
                rest_.remove_prefix(1);
                continue;
            }
            const auto name = word();
            if (is_free_name(name) && !holds(found, name)) found.push_back(name);
        }
        return found;
    }

  private:
    [[noreturn]] void fail() const { throw no_formula(text_); }
    static Quantity value(Outcome<Quantity> outcome) {
        if (!outcome) throw outcome.problem();
        return outcome.value();
    }

    void skip() {
        while (!rest_.empty() && (rest_.front() == ' ' || rest_.front() == '\t')) rest_.remove_prefix(1);
    }
    bool take(char sign) {
        skip();
        if (!rest_.starts_with(sign)) return false;
        rest_.remove_prefix(1);
        return true;
    }

    /// Only plain amounts can be multiplied. 20 degC is a place on a scale, not an amount.
    static const Quantity& amount(const Quantity& a) {
        if (a.unit.offset != 0.0) {
            throw Problem{"E-UNIT", std::format("A temperature in {} cannot be multiplied", a.unit.text),
                          "Give it in K"};
        }
        return a;
    }
    static double number(const Quantity& a, std::string_view where) {
        if (a.unit.dimension != kNone) {
            throw Problem{"E-UNIT",
                          std::format("{} needs a number without a unit, not {}", where, a.unit.text),
                          "Divide by a value of the same kind"};
        }
        return a.si;
    }
    static Quantity scaled(const Quantity& a, const Quantity& b, int direction) {
        Dimension dimension;
        for (std::size_t i = 0; i < 7; ++i) {
            dimension.powers[i] = a.unit.dimension.powers[i] + direction * b.unit.dimension.powers[i];
        }
        return plain(direction > 0 ? a.si * b.si : a.si / b.si, dimension);
    }

    Quantity sum() {
        if (++depth_ > kDeepest) fail();
        auto left = product();
        while (true) {
            if (take('+')) {
                left = value(add(left, product()));
            } else if (take('-')) {
                auto right = product();
                const bool both_scales = left.unit.offset != 0.0 && right.unit.offset != 0.0;
                if (both_scales) {
                    left = plain(left.si - right.si, left.unit.dimension);
                } else {
                    right.si = -amount(right).si;
                    left = value(add(left, right));
                }
            } else {
                --depth_;
                return left;
            }
        }
    }

    Quantity product() {
        auto left = signed_power();
        while (true) {
            if (take('*')) {
                left = scaled(amount(left), amount(signed_power()), 1);
            } else if (take('/')) {
                left = scaled(amount(left), amount(signed_power()), -1);
            } else {
                return left;
            }
        }
    }

    Quantity signed_power() {
        if (take('-')) {
            auto result = signed_power();
            // -5 degC is five below zero on its scale, so only the number changes its sign.
            result.si = 2 * result.unit.offset - result.si;
            return result;
        }
        take('+');
        return power(primary());
    }

    Quantity power(const Quantity& base) {
        if (!take('^')) return base;
        const bool below = take('-');
        const double exponent = number(primary(), "A power") * (below ? -1 : 1);
        return raised(base, exponent);
    }

    Quantity raised(const Quantity& base, double exponent) const {
        Dimension dimension;
        for (std::size_t i = 0; i < 7; ++i) {
            const double wanted = amount(base).unit.dimension.powers[i] * exponent;
            if (std::abs(wanted) > 100 || wanted != std::round(wanted)) {
                throw Problem{"E-UNIT", std::format("{} cannot have the power {}", base.unit.text, exponent),
                              "Use a power that gives whole units"};
            }
            dimension.powers[i] = static_cast<int>(wanted);
        }
        return plain(std::pow(base.si, exponent), dimension);
    }

    Quantity primary() {
        skip();
        if (take('(')) {
            const auto result = sum();
            if (!take(')')) fail();
            return result;
        }
        if (rest_.empty()) fail();
        if (is_digit(rest_.front()) || rest_.front() == '.') return number_with_unit();
        if (!is_letter(rest_.front())) fail();
        const auto name = word();
        if (holds(kFunctions, name)) return function(name);
        if (name == "pi") return plain(std::numbers::pi, kNone);
        if (const auto unit = unit_named(name)) return {unit->factor + unit->offset, *unit};
        return value(value_of_(name));
    }

    Quantity number_with_unit() {
        double si = 0.0;
        const auto [stop, error] = std::from_chars(rest_.data(), rest_.data() + rest_.size(), si);
        if (error != std::errc{}) fail();
        rest_.remove_prefix(static_cast<std::size_t>(stop - rest_.data()));
        if (take('%')) return plain(si * 0.01, kNone);
        if (rest_.empty() || !is_letter(rest_.front())) return plain(si, kNone);
        const auto name = word();
        const auto unit = unit_named(name);
        if (!unit) throw parse_unit(name).problem();
        const Quantity one = power(plain(unit->factor, unit->dimension));
        if (one.unit.dimension == unit->dimension) return {si * unit->factor + unit->offset, *unit};
        return {si * one.si, one.unit};
    }

    /// People also write cm2 for cm^2.
    static std::optional<Unit> unit_named(std::string_view name) {
        if (auto unit = parse_unit(name)) return unit.value();
        const auto letters = name.find_last_not_of("0123456789") + 1;
        if (letters == 0 || letters == name.size()) return std::nullopt;
        const auto text = std::format("{}^{}", name.substr(0, letters), name.substr(letters));
        if (auto unit = parse_unit(text)) return unit.value();
        return std::nullopt;
    }

    std::string word() {
        std::size_t length = 0;
        while (length < rest_.size() && (is_letter(rest_[length]) || is_digit(rest_[length]))) ++length;
        const std::string name(rest_.substr(0, length));
        rest_.remove_prefix(length);
        return name;
    }

    Quantity function(const std::string& name) {
        if (!take('(')) fail();
        auto first = sum();
        if (name == "min" || name == "max") {
            while (take(',')) {
                const auto next = sum();
                if (next.unit.dimension != first.unit.dimension) {
                    throw Problem{
                        "E-UNIT",
                        std::format("{} and {} cannot be compared", first.unit.text, next.unit.text),
                        "Use values of the same kind"};
                }
                if (name == "min" ? next.si < first.si : next.si > first.si) first = next;
            }
        } else if (name == "sqrt") {
            first = raised(first, 0.5);
        } else if (name == "abs") {
            first.si = std::abs(amount(first).si);
        } else {
            const double x = number(first, name);
            first.si = name == "sin"   ? std::sin(x)
                       : name == "cos" ? std::cos(x)
                       : name == "tan" ? std::tan(x)
                       : name == "exp" ? std::exp(x)
                                       : std::log(x);
        }
        if (!take(')')) fail();
        return first;
    }

    std::string_view text_, rest_;
    const Lookup& value_of_;
    int depth_ = 0;
};

}  // namespace

Outcome<Quantity> evaluate(std::string_view text, const Lookup& value_of) {
    const std::string readable = readable_signs(text);
    try {
        const auto value = Reader(readable, value_of).all();
        if (std::isfinite(value.si)) return value;
        return Problem{"E-INPUT", std::format("\"{}\" gives no usable number", text),
                       "Check for a division by zero"};
    } catch (const Problem& problem) {
        return problem;
    }
}

Outcome<Dimension> dimension_of(std::string_view text, const Lookup& value_of) {
    const auto value = evaluate(text, value_of);
    if (!value) return value.problem();
    return value.value().unit.dimension;
}

std::vector<std::string> names_in(std::string_view text) {
    const std::string readable = readable_signs(text);
    // Only the form counts here, not whether the units fit.
    const Lookup one = [](const std::string&) -> Outcome<Quantity> { return plain(1.0, kNone); };
    try {
        Reader(readable, one).all();
    } catch (const Problem& problem) {
        if (problem.code != "E-UNIT") return {};
    }
    return Reader(readable, one).names();
}

bool is_free_name(const std::string& name) {
    if (name.empty() || !is_letter(name.front()) || name == "pi" || holds(kFunctions, name)) {
        return false;
    }
    if (!std::ranges::all_of(name, [](char c) { return is_letter(c) || is_digit(c); })) return false;
    const auto value =
        evaluate("1 " + name, [](const std::string&) -> Outcome<Quantity> { return Problem{}; });
    return !value.ok();
}

std::optional<Dimension> dimension_named(std::string_view name) {
    const auto* found = std::ranges::find(kDimensions, name, &Named::name);
    if (found == std::end(kDimensions)) return std::nullopt;
    return found->dimension;
}

std::string name_of(const Dimension& dimension) {
    if (dimension == kNone) return "number";
    const auto* found = std::ranges::find(kDimensions, dimension, &Named::dimension);
    return found != std::end(kDimensions) ? std::string(found->name) : "value in " + si_unit(dimension);
}

std::string si_unit(const Dimension& dimension) {
    const auto* found = std::ranges::find(kDimensions, dimension, &Named::dimension);
    if (found != std::end(kDimensions)) return std::string(found->unit);
    constexpr std::string_view kBase[] = {"m", "kg", "s", "K", "A", "mol", "cd"};
    std::string above, below;
    for (std::size_t i = 0; i < 7; ++i) {
        const int power = dimension.powers[i];
        if (power == 0) continue;
        auto& side = power > 0 ? above : below;
        side += (power > 0 ? (above.empty() ? "" : "*") : "/") + std::string(kBase[i]);
        if (std::abs(power) > 1) side += std::format("^{}", std::abs(power));
    }
    return (above.empty() && !below.empty() ? "1" : above) + below;
}

}  // namespace matrix::units
