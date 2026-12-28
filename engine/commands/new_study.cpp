#include "engine/commands/new_study.hpp"

#include <algorithm>
#include <format>

namespace matrix::engine {
namespace {

constexpr const char* kStart = R"(format: 1
study: {0}
description: {1}

part: {{item: {2}}}    # {3}

{4}
# Pieces of the part, as shares of its length: from its low end (0) to its high end (1). Add your own,
# with any name.
regions:
  low_end: {{along: [0, 0.1]}}
  high_end: {{along: [0.9, 1]}}

)";

constexpr const char* kOwnMesh =
    R"(# Without a size, elements are 1/20 of the diagonal of the shape. Smaller ones are more exact, and slower.
mesh:
  mesher: {mesher}
  # size: 5 mm           # length of element edges
  # max_change: 0.3 mm   # how far the skin may move
  allow_holes: false     # true runs a shape with holes too. The mesher then closes them as it can
)";

constexpr const char* kBone =
    R"(# Example values. A real bone is hollow, has a spongy core at its ends, and is stiffer along its length.
material:
  name: compact bone
  density:
    value: 1900 kg/m^3
    source: https://doi.org/10.1016/j.jmbbm.2008.08.005 (one human femur, table 1, all places)
    uncertainty: 70 kg/m^3
  mechanical:
    model: neo-Hookean
    parameters:
      youngs_modulus:
        value: 19.9 GPa
        source: https://doi.org/10.1016/S0021-9290(03)00257-4 (human femoral shaft, 34 donors, without its pores)
        uncertainty: 1.8 GPa
      poisson_ratio:
        value: 0.3
        source: Assumed. Common in models of bone, not measured here

steps:
  - id: press
    solver: {solver}
    physics: [structure]
    # hold: stays where it is. move: value is a distance. load: value is a force, shared by the region.
    # Values are along x, y, and z.
    conditions:
      - {kind: hold, where: low_end}
      - {kind: load, where: high_end, value: [0 N, 0 N, -100 N]}
    settings: {steps: 5}   # the load grows in so many steps
)";

constexpr const char* kMuscle = R"(# Example values, not measured on this muscle.
material:
  name: muscle, simple
  density:
    value: 1055.8 kg/m^3
    source: https://doi.org/10.1038/s41598-021-81489-w (muscles of adult rabbits)
  mechanical:
    model: [neo-Hookean, active fiber stress]
    parameters:
      youngs_modulus:
        value: 500 kPa
        source: Chosen, not measured. Resting muscle is softer, but a softer solid cannot carry the full pull
      poisson_ratio:
        value: 0.45
        source: Chosen. Muscle hardly changes its volume, near 0.5, but our elements are too stiff there
      active_stress:
        value: 171 kPa
        source: https://doi.org/10.1113/JP284092 (human gracilis, 12 people)
        uncertainty: 84 kPa
      force_length_width:
        value: 0.45
        source: https://doi.org/10.1115/1.1531112, value as in OpenSim's Thelen2003Muscle

# Fibres run from one region to the other
fibres: {start: low_end, end: high_end}

steps:
  - id: contract
    solver: {solver}
    physics: [structure]
    conditions:
      - {kind: hold, where: low_end}
      - {kind: hold, where: high_end}
      - {kind: activation, value: 1}   # 0 is a resting muscle, 1 a fully active one
    settings: {steps: 10}   # the pull grows in so many steps
)";

constexpr const char* kEnd = R"(
resources:
  cores: 2
  time: 20 min   # for the mesher and the solver together
)";

std::string with(std::string text, const std::string& place, const std::string& name) {
    return text.replace(text.find(place), place.size(), name);
}

/// No example values: the conditions come from commands or by hand.
constexpr const char* kParts = R"(format: 1
study: {0}

# Add more with AddPart. The material is the one that the part has in the project, or one from here.
parts:
  - {{item: {1}{2}}}

steps:
  - id: step-1
    solver: {3}
    physics: structure
    end_time: 1 s
    settings: {{steps: 10}}

# When: every_steps: 1, or every: 0.1 s, or at: [0.2 s, 1 s]
outputs:
  values: [movement, stress]
  every_steps: 1

resources:
  cores: 2
  time: 20 min
)";

}  // namespace

std::string text_of(const NewStudy& study) {
    if (study.for_parts) {
        const auto mesh = study.mesh.empty() ? "" : ", mesh: " + study.mesh;
        return std::format(kParts, study.name, study.part.id, mesh, study.solver);
    }
    const auto* what = study.is_muscle ? "Held at both ends and fully active"
                                       : "Held at the low end, pressed at the high end";
    const auto mesh = study.mesh.empty() ? with(kOwnMesh, "{mesher}", study.mesher)
                                         : std::format("mesh: {{item: {}}}\n", study.mesh);
    auto name = study.part.name;
    std::ranges::replace_if(
        name, [](char c) { return c == '\n' || c == '\r'; }, ' ');  // it stands in a comment
    return std::format(kStart, study.name, what, study.part.id, name, mesh) +
           with(study.is_muscle ? kMuscle : kBone, "{solver}", study.solver) + kEnd;
}

bool is_muscle(const Item& part) {
    return part.settings.is_object() && part.settings.value("kind", "") == "muscle";
}

}  // namespace matrix::engine
