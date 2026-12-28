#include "engine/commands/new_flow.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <format>

namespace matrix::engine {
namespace {

constexpr const char* kStart = R"(format: 1
study: {0}
description: {1} flows past a part

parts:
  - {{item: {2}}}    # {3}

)";

constexpr const char* kAir = R"(# Dry air at 20 degC and one atmosphere
materials:
  air:
    density: 1.204 kg/m^3
    viscosity: 18.2 uPa*s
    heat_capacity: 1006 J/kg/K
    conductivity: 0.0257 W/m/K
    thermal_expansion: 0.00341 1/K
    source: https://doi.org/10.1063/1.1285884 and https://doi.org/10.1063/1.555744, rounded
)";

constexpr const char* kWater = R"(# Pure water at 20 degC and one atmosphere
materials:
  water:
    density: 998.2 kg/m^3
    viscosity: 1.002 mPa*s
    heat_capacity: 4184 J/kg/K
    conductivity: 0.598 W/m/K
    thermal_expansion: 0.000207 1/K
    source: https://doi.org/10.1063/1.1461829 and https://doi.org/10.1063/1.3088050, rounded
)";

constexpr const char* kSpace = R"(
# The box that holds the fluid. Conditions can name its sides: inlet, outlet, y_low, y_high, z_low, z_high.
space:
  fluid: {0}
  flow: around           # or inside a hollow part
  direction: x           # from the inlet to the outlet
  before: {1} mm         # from the inlet to the part
  behind: {2} mm
  beside: {1} mm
  cells: {{size: {3} mm, finer_at_parts: 2, layers: 0}}
  turbulence: none       # averaged for a fast flow

steps:
  - id: flow
    solver: {4}
    physics: flow        # or "flow and heat"
    end_time: {5} s
    settings: {{steps: 50}}   # at most so long is one small step
    conditions:
      - {{kind: speed, name: incoming, where: inlet, value: [{6} m/s, 0 m/s, 0 m/s]}}
      - {{kind: pressure, name: outgoing, where: outlet, value: 0 Pa}}
      - {{kind: still, name: skin, where: {7}}}
      - {{kind: slip, name: sides, where: [y_low, y_high, z_low, z_high]}}

outputs: {{every: {8} s}}

resources:
  cores: 1
  time: 20 min
)";

/// With two digits that count, so that the file is easy to read.
double rounded(double value) {
    const double unit = std::pow(10.0, std::floor(std::log10(value)) - 1.0);
    return std::stod(std::format("{:.6g}", std::round(value / unit) * unit));
}

/// A name with signs of YAML would end the list it stands in.
std::string quoted(const std::string& text) {
    std::string all = "\"";
    for (const char c : text) {
        if (c == '"' || c == '\\') all += '\\';
        all += c == '\n' || c == '\r' ? ' ' : c;
    }
    return all + "\"";
}

}  // namespace

std::string text_of(const NewFlow& flow) {
    constexpr double kCells = 8000.0;  // in the space, without the finer ones
    std::array<double, 3> size{};
    for (std::size_t axis = 0; axis < 3; ++axis) size[axis] = flow.box.high[axis] - flow.box.low[axis];
    const double free = rounded(std::max(0.6 * std::max(size[1], size[2]), size[0]));
    const double behind = rounded(2.0 * free);
    const double length = size[0] + free + behind;
    const double volume = length * (size[1] + 2.0 * free) * (size[2] + 2.0 * free);
    const double speed = flow.is_water ? 0.1 : 0.5;
    const double every = rounded(length / speed / 5.0);  // the fluid passes once
    const std::string fluid = flow.is_water ? "water" : "air";
    auto shown = flow.part_name;
    std::ranges::replace_if(
        shown, [](char c) { return c == '\n' || c == '\r'; }, ' ');  // it stands in a comment
    return std::format(kStart, flow.name, flow.is_water ? "Water" : "Air", flow.part, shown) +
           (flow.is_water ? kWater : kAir) +
           std::format(kSpace, fluid, 1e3 * free, 1e3 * behind, 1e3 * rounded(std::cbrt(volume / kCells)),
                       flow.solver, 5.0 * every, speed, quoted(flow.part_name), every);
}

}  // namespace matrix::engine
