#include "engine/commands/new_flow.hpp"

#include <format>

namespace matrix::engine {

std::string channel_text(const std::string& name, const std::string& solver) {
    return std::format(R"(format: 1
study: {}
description: Water flows through a plain channel

# Pure water at 20 degC and one atmosphere
materials:
  water:
    density: 998.2 kg/m^3
    viscosity: 1.002 mPa*s
    source: https://doi.org/10.1063/1.1461829 and https://doi.org/10.1063/1.3088050, rounded

# A box that starts at 0, 0, 0. Conditions can name its sides: inlet, outlet, y_low, y_high, z_low, z_high.
space:
  fluid: water
  box: [100 mm, 20 mm, 20 mm]
  direction: x           # from the inlet to the outlet
  cells: {{size: 2 mm}}

steps:
  - id: flow
    solver: {}
    physics: flow
    end_time: 1 s
    settings: {{steps: 50}}   # one small step is at most so long
    conditions:
      - {{kind: speed, name: incoming, where: inlet, value: [0.05 m/s, 0 m/s, 0 m/s]}}
      - {{kind: pressure, name: outgoing, where: outlet, value: 0 Pa}}
      - {{kind: still, name: walls, where: [y_low, y_high, z_low, z_high]}}

outputs: {{every: 0.2 s}}

resources:
  cores: 1
  time: 5 min
)",
                       name, solver);
}

}  // namespace matrix::engine
