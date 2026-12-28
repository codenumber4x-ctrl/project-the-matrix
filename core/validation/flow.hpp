#pragma once

#include <array>
#include <string>
#include <vector>

#include "core/commands/command.hpp"

/// What only a study of a flow has: the space around or inside a part, and the fluid in it. Conditions,
/// steps, and saved moments are those of every study.
namespace matrix::validation {

/// The sides of the space, for conditions. Inside a part only these three are there.
inline constexpr const char* kInlet = "inlet";
inline constexpr const char* kOutlet = "outlet";
inline constexpr const char* kPartSide = "part";

struct FlowSide {
    std::string name;  ///< inlet, outlet, part, or y_low, y_high, and so on for the other sides
    std::string kind;  ///< inlet, outlet, part, wall, symmetry, or open
};

/// A box in metres, from its low to its high corner.
struct Box {
    std::array<double, 3> low{};
    std::array<double, 3> high{};
};

/// The box that holds the fluid, and its cells.
struct FlowSpace {
    bool inside = false;     ///< the fluid fills the part. Else it flows around it
    std::size_t axis = 0;    ///< x, y, or z, along which it flows
    bool backwards = false;  ///< from high to low
    double before_m = 0.0;   ///< free space from the inlet to the part. Inside: cut off from the part
    double behind_m = 0.0;   ///< the same at the outlet
    double beside_m = 0.0;   ///< free space on the other four sides
    std::vector<FlowSide> sides{};

    double size_m = 0.0;    ///< of a cell far from the part
    int finer_at_part = 0;  ///< so many times cut in half there
    int layers = 0;         ///< of thin cells on the part

    /// The box around a part with these ends. E-SHAPE if too little is left.
    [[nodiscard]] Outcome<Box> around(const Box& part) const;
};

/// All values in SI units.
struct Fluid {
    std::string name;
    double density = 0.0;
    double viscosity = 0.0;
    double heat_capacity = 0.0;  ///< this and the next two are 0 without heat
    double conductivity = 0.0;
    double expansion = 0.0;
};

}  // namespace matrix::validation
