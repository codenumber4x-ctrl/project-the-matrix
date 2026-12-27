#pragma once

#include <array>
#include <string>
#include <string_view>

#include "core/errors/outcome.hpp"

namespace matrix::units {

/// Powers of metre, kilogram, second, kelvin, ampere, mole, candela.
struct Dimension {
    std::array<int, 7> powers{};
    bool operator==(const Dimension&) const = default;
};

inline constexpr Dimension kNone{};
inline constexpr Dimension kLength{{1, 0, 0, 0, 0, 0, 0}};
inline constexpr Dimension kMass{{0, 1, 0, 0, 0, 0, 0}};
inline constexpr Dimension kTime{{0, 0, 1, 0, 0, 0, 0}};
inline constexpr Dimension kTemperature{{0, 0, 0, 1, 0, 0, 0}};
inline constexpr Dimension kForce{{1, 1, -2, 0, 0, 0, 0}};
inline constexpr Dimension kPressure{{-1, 1, -2, 0, 0, 0, 0}};
inline constexpr Dimension kDensity{{-3, 1, 0, 0, 0, 0, 0}};

/// si = value * factor + offset. Only degrees Celsius and Fahrenheit have an offset.
struct Unit {
    double factor = 1.0;
    double offset = 0.0;
    Dimension dimension{};
    std::string text;
};

/// A number in SI units that remembers the unit the user wrote.
struct Quantity {
    double si = 0.0;
    Unit unit;
};

/// Reads kPa, N*m, kg/m^3, or degC.
Outcome<Unit> parse_unit(std::string_view text);

/// Reads "20 N" or "1.5 mm". A length without a unit is refused, never guessed.
Outcome<Quantity> parse_quantity(std::string_view text, const Dimension& expected);

/// The number to show in another unit.
Outcome<double> convert(const Quantity& value, const Unit& unit);

Outcome<Quantity> add(const Quantity& a, const Quantity& b);

}  // namespace matrix::units
