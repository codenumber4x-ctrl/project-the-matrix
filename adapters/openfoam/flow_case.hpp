#pragma once

#include <filesystem>
#include <map>
#include <string>
#include <vector>

#include "core/geometry/shapes.hpp"
#include "core/validation/study.hpp"

/// OpenFOAM keeps a calculation as a folder of text files, a case.
namespace matrix::openfoam {

/// The folder of the case, in the folder of a run.
inline constexpr const char* kCaseFolder = "openfoam";

/// The skin of a part, or of a named region on it.
struct Skin {
    std::string name;  ///< in the study
    std::string part;  ///< that a region lies on, or empty
    geometry::Surface surface;
};

/// A part of the skin of the fluid, where conditions can be given. OpenFOAM calls it a patch.
struct Patch {
    std::string name;  ///< in the study
    std::string part;  ///< that a region lies on, or empty
    std::string word;  ///< in OpenFOAM, which allows fewer signs
    std::string kind;  ///< inlet, outlet, wall, symmetry, open, or part
};

/// Runs of the solver, one after another. There is more than one when the moments to save are not even.
struct Stage {
    double until = 0.0;  ///< seconds, or rounds of a steady flow
    double every = 0.0;
};

/// All that a case needs, in SI units.
struct FlowCase {
    std::vector<Skin> skins;
    std::vector<Patch> patches;  ///< the sides of the space, then the skins
    validation::FlowSpace space;
    validation::Box box;
    std::map<std::string, double> fluid;
    std::vector<validation::SetupCondition> conditions;  ///< those of the step last
    std::vector<validation::SetupCurve> curves;
    bool has_heat = false;
    bool steady = false;
    double end_s = 1.0;
    int steps = 10;
    std::vector<Stage> stages;
    Json own = Json::object();          ///< of the step, in OpenFOAM's words, see write_case_folder
    Json own_fluid = Json::object();    ///< entries of transportProperties
    Json own_outputs = Json::object();  ///< function objects

    [[nodiscard]] std::string application() const;              ///< the program that solves it
    [[nodiscard]] double value(const std::string& name) const;  ///< of the fluid
    /// The last condition of one of these kinds that acts there. Null if none.
    [[nodiscard]] const validation::SetupCondition* condition(const Patch& patch,
                                                              std::initializer_list<const char*> kinds) const;
};

/// Kinds of physics that it can solve.
inline constexpr const char* kFlow = "flow";
inline constexpr const char* kFlowHeat = "flow and heat";

/// What is missing or contradicts itself in a study of a flow. Its shapes are not read.
std::vector<validation::Mistake> check_flow(const validation::Study& study);

/// Reads the shapes too. Only for a study without mistakes.
Outcome<FlowCase> flow_case_of(const validation::Study& study);

/// Writes the case and gives the names of its files, from `folder` on.
///
/// `own` may hold: application, the program; and entries by the name of their file, such as system/fvSchemes
/// or 0/U, laid over ours. Text in place of entries is the whole file. A condition may hold entries by the
/// name of their field, such as U: {type: fixedValue, value: uniform (1 0 0)}.
Outcome<std::vector<std::string>> write_case_folder(const FlowCase& flow,
                                                    const std::filesystem::path& folder);

/// controlDict for one stage.
Json control_of(const FlowCase& flow, const Stage& stage);

/// How many cells the space will have, roughly.
double estimated_cells(const validation::FlowSpace& space, const validation::Box& box, double skin_m2);

/// A name without signs that OpenFOAM does not allow.
std::string word_of(const std::string& name);

}  // namespace matrix::openfoam
