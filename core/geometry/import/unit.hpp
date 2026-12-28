#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "core/units/quantity.hpp"

namespace matrix::geometry {

/// The line that our own files hold, so that nobody has to ask for their unit again.
std::string unit_note(const units::Unit& unit);

/// Lengths of a file in metres are its numbers times the factor of this unit. Only files with our line say
/// their unit, so others need one from the user, else E-UNIT.
Outcome<units::Unit> unit_of(std::string_view data, const std::string& file,
                             const std::optional<units::Unit>& unit);

/// Refuses a unit that is not a length.
Outcome<units::Unit> check_length(const units::Unit& unit);

}  // namespace matrix::geometry
