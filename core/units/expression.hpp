#pragma once

#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "core/units/quantity.hpp"

namespace matrix::units {

/// Gives the value of a name in a formula, or the problem with it.
using Lookup = std::function<Outcome<Quantity>(const std::string& name)>;

/// Works out "20 N", "30 N/cm2", "hand_load * arm_length", or "sqrt(area) + 2 mm". Knows + - * / ^, brackets,
/// pi, sqrt, abs, min, max, sin, cos, tan, exp, and log. Units that do not fit are refused.
Outcome<Quantity> evaluate(std::string_view text, const Lookup& value_of);

/// For the user's own equations.
Outcome<Dimension> dimension_of(std::string_view text, const Lookup& value_of);

/// The names in a formula that are neither units nor functions. Empty if it is no formula.
std::vector<std::string> names_in(std::string_view text);

/// A name for a value must not already mean a unit or a function.
[[nodiscard]] bool is_free_name(const std::string& name);

/// By the word that InputInfo::kind uses, such as length or pressure.
std::optional<Dimension> dimension_named(std::string_view name);
std::string name_of(const Dimension& dimension);

/// The SI unit, such as N or kg*m/s.
std::string si_unit(const Dimension& dimension);

}  // namespace matrix::units
