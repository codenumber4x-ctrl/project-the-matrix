#pragma once

#include <array>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "core/commands/command.hpp"
#include "core/validation/flow.hpp"

/// The one form of a study with a list of parts, for every kind of physics: solids, flow, heat, and so on.
/// Everything here is in our own words and in SI units, so that another solver can take over. What only one
/// tool has is in `tools`, under the name of that tool.
namespace matrix::validation {

struct SetupPart {
    std::string name;
    std::string item;  ///< ID of the part
    std::string mesh;  ///< ID of its mesh. Empty for a solver that makes its own
    std::filesystem::path shape, mesh_file;
    std::string mesh_unit;
    std::string material;
    bool rigid = false;
};

/// A named place on a part, kept by the project.
struct SetupRegion {
    std::string name;
    std::string item;  ///< its ID
    std::string part;  ///< ID of its part
    std::filesystem::path file;
};

struct SetupMaterial {
    std::string name;
    std::map<std::string, double> values;  ///< by the name in the study, such as density or viscosity
    Json tools = Json::object();
};

/// How a value changes over time: pairs of a time in seconds and a number.
struct SetupCurve {
    std::string name;
    std::vector<std::array<double, 2>> points;
    std::string shape = "straight";  ///< between the points: straight, steps, or smooth
};

/// A kind of condition that a study can name. The list is open: a solver may add its own.
struct ConditionKind {
    std::string name;      ///< such as hold, load, contact, speed, or temperature
    std::string quantity;  ///< of its value, as in a schema: force, speed, ... Empty: it has no value
    int count = 1;         ///< of numbers in the value: 1, or 3 for x, y, and z
    std::string help;
};

std::vector<ConditionKind> condition_kinds();
/// For an adapter, when it is registered. A kind that is there already must have the same value.
std::optional<Problem> add_condition_kind(ConditionKind kind);

/// What happens at some place.
struct SetupCondition {
    std::string name;
    std::string kind;                ///< one of condition_kinds(), or "feature" for what is only in `tools`
    std::vector<std::string> where;  ///< names of regions, of parts for all of them, or of sides of the space
    std::vector<double> value;       ///< one number, or three for x, y, and z
    std::string over_time;           ///< a curve that the value is multiplied by
    std::string axes = "xyz";        ///< that a hold keeps
    std::string how = "sliding";     ///< of a contact: sliding or tied
    double friction = 0.0;           ///< of a contact
    Json tools = Json::object();
};

struct SetupStep {
    std::string id;
    std::string solver;
    std::string physics = "structure";  ///< its kind: structure, flow, or any that the solver offers
    bool steady = false;                ///< no time passes. `steps` is then the most rounds it may take
    double end_time_s = 1.0;            ///< how long it lasts. 0 when it is steady
    int steps = 10;                     ///< small steps that it is solved in
    bool dynamic = false;               ///< mass resists a change of speed
    std::vector<SetupCondition> conditions;
    Json tools = Json::object();
};

/// Only one of the three ways to say when is used.
struct SetupOutputs {
    std::vector<std::string> values;  ///< such as movement, stress, speed, or pressure
    int every_steps = 1;              ///< steps, or rounds of a steady solver. 0: not by steps
    double every_s = 0.0;             ///< 0: not by even times
    std::vector<double> at_s;
    Json tools = Json::object();  ///< lists of values in the words of a tool
};

struct Setup {
    std::filesystem::path model_file;  ///< a file of the solver with mesh and regions, in place of parts
    std::vector<SetupPart> parts;
    std::vector<SetupRegion> regions;  ///< those that the study uses
    std::vector<std::string> sides;    ///< named sides of the space around the parts, such as inlet or y_low
    std::optional<FlowSpace> space;    ///< that a fluid flows through
    std::vector<SetupMaterial> materials;
    std::vector<SetupCurve> curves;
    std::vector<SetupCondition> conditions;  ///< in every step
    std::vector<SetupStep> steps;
    SetupOutputs outputs;

    /// The end of the last step.
    [[nodiscard]] double end_s() const;
    /// The times that must be saved, with the end. Empty when every so many steps are saved, because a
    /// solver may choose its own steps.
    [[nodiscard]] std::vector<double> wanted_times() const;
    /// The step that this time belongs to. A step ends at its own end time.
    [[nodiscard]] std::size_t step_at(double time_s) const;
    [[nodiscard]] double start_s(std::size_t step) const;
    /// How much of the value of a condition is there. Without a curve, it grows evenly during its first step,
    /// and then stays.
    [[nodiscard]] double share_at(const SetupCondition& condition, std::size_t first_step,
                                  double time_s) const;
};

/// Everything that is used, in SI units, for settings.yaml of a run.
Json as_json(const Setup& setup);

}  // namespace matrix::validation
