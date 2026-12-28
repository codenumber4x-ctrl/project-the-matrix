#pragma once

#include <array>
#include <optional>
#include <string>
#include <vector>

#include "core/errors/outcome.hpp"

/// What only a study of a flow has: the space around or inside its parts. The fluid is one of the materials,
/// and conditions, steps, and saved moments are those of every study.
namespace matrix::validation {

inline constexpr const char* kInlet = "inlet";
inline constexpr const char* kOutlet = "outlet";

/// Conditions can name it like a region.
struct SpaceSide {
    std::string name;  ///< inlet, outlet, or y_low, y_high, and so on for the other sides
    std::string kind;  ///< inlet, outlet, wall, symmetry, or open
};

/// In metres, from its low to its high corner.
struct Box {
    std::array<double, 3> low{};
    std::array<double, 3> high{};
};

/// The box that holds the fluid, and its cells. The solver makes them.
struct FlowSpace {
    std::string fluid;                                     ///< a material of the study
    std::optional<std::array<double, 3>> size_of_box_m{};  ///< a plain box from 0, 0, 0, without parts
    bool inside = false;     ///< the fluid fills the part. Else it flows around the parts
    std::size_t axis = 0;    ///< x, y, or z, along which it flows
    bool backwards = false;  ///< from high to low
    double before_m = 0.0;   ///< free space from the inlet to the parts. Inside: cut off from the part
    double behind_m = 0.0;   ///< the same at the outlet
    double beside_m = 0.0;   ///< free space on the other four sides
    std::vector<SpaceSide> sides{};

    double size_m = 0.0;     ///< of a cell far from the parts
    int finer_at_parts = 0;  ///< so many times cut in half there
    int layers = 0;          ///< of thin cells on the parts

    bool averaged = false;  ///< with a model of the whirls that are smaller than a cell
    double start_K = 0.0;   ///< temperature of the fluid at the start
    std::array<double, 3> gravity{};

    /// The box around parts with these ends. E-SHAPE if too little is left.
    [[nodiscard]] Outcome<Box> around(const Box& parts) const;
};

}  // namespace matrix::validation
