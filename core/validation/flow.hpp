#pragma once

#include <array>
#include <filesystem>
#include <string>
#include <vector>

#include "core/commands/command.hpp"

/// The part of a study file that is about a fluid around or inside a part. Its words belong to no solver.
/// What only one solver has stands under the name of that solver, and becomes Study::raw.
namespace matrix::validation {

/// The sides of the box that holds the fluid, and the part itself.
inline constexpr const char* kInlet = "inlet";
inline constexpr const char* kOutlet = "outlet";
inline constexpr const char* kPartSide = "part";
inline constexpr const char* kWalls = "walls";  ///< all other sides of the box that are walls

struct FlowSide {
    std::string name;  ///< inlet, outlet, part, or y_low, y_high, and so on for the other sides
    std::string kind;  ///< inlet, outlet, part, wall, symmetry, or open
};

struct FlowCondition {
    std::string where;  ///< a side, or walls
    std::string kind;   ///< speed, flow_rate, pressure, still, slip, temperature, or heat_flux
    double value = 0.0;
};

struct Fluid {
    std::string name;
    double density = 0.0;
    double viscosity = 0.0;
    double heat_capacity = 0.0;
    double conductivity = 0.0;
    double expansion = 0.0;
};

/// All values in SI units.
struct FlowStudy {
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

    Fluid fluid{};
    Json sources = Json::object();  ///< of its values, and how they were written

    bool has_heat = false;
    std::string turbulence{};  ///< none or averaged
    double end_s = 0.0;        ///< of a flow that changes
    double save_every_s = 0.0;
    int rounds = 0;  ///< above 0: looks only for the flow that no longer changes, with at most so many
    int save_every_rounds = 0;
    double start_K = 0.0;  ///< temperature of the fluid at the start
    std::array<double, 3> gravity{};
    std::vector<FlowCondition> conditions{};

    [[nodiscard]] bool is_steady() const { return rounds > 0; }
    /// The condition of one of these kinds on a side, also when it was given for all walls. Null if none.
    [[nodiscard]] const FlowCondition* condition(const FlowSide& side,
                                                 const std::vector<std::string>& kinds) const;
};

/// For settings.yaml.
Json as_json(const FlowStudy& flow);

/// A box in metres, from its low to its high corner.
struct FlowBox {
    std::array<double, 3> low{};
    std::array<double, 3> high{};
};
/// The space for the fluid around a part with these ends. E-SHAPE if too little is left.
Outcome<FlowBox> space_for(const FlowStudy& flow, const FlowBox& part);

/// A new study file with example values that can be run at once.
struct NewFlow {
    std::string name;
    std::string part;       ///< the item
    std::string part_name;  ///< for a comment
    std::string solver;
    std::string fluid = "air";  ///< or water
    FlowBox box{};              ///< of the part
};
std::string text_of(const NewFlow& flow);

}  // namespace matrix::validation
