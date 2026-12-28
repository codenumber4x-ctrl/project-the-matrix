#pragma once

#include "adapters/catalogue/catalogue.hpp"
#include "adapters/contract/solver.hpp"

/// Studies with a list of parts, in FEBio's words. Everything that FEBio has can be used through the section
/// `febio` of a material, condition, step, or of the outputs.
namespace matrix::febio {

inline constexpr const char* kPlotFile = "model.xplt";

/// The whole model.feb.
Outcome<std::string> write_setup(const adapters::SolverStep& step, const adapters::Catalogue& catalogue);
/// All moments that are wanted, with their fields. When `all` is false, a run that ended early gives what it
/// has.
Outcome<adapters::SolverResults> read_setup(const adapters::SolverStep& step,
                                            const adapters::Catalogue& catalogue,
                                            const std::filesystem::path& folder, bool all);
/// Before there is a mesh: the names of features, their settings, and units.
std::vector<validation::Mistake> check_setup(const validation::Setup& setup,
                                             const adapters::Catalogue& catalogue);

/// The variables of the plot file that a study asks for.
Outcome<std::vector<std::string>> plot_variables(const validation::Setup& setup,
                                                 const adapters::Catalogue& catalogue);

/// The module of FEBio for a kind of physics: solid for structure, else the name of a module.
Outcome<std::string> module_for(const std::string& physics, const adapters::Catalogue& catalogue);

/// See rounding_N. 0 when the materials do not say how stiff they are.
double rounding_of(const adapters::SolverStep& step);

/// Our names of values, and FEBio's.
struct PlotName {
    const char* ours;
    const char* febio;
    const char* field;  ///< with its unit
};
const std::vector<PlotName>& plot_names();

}  // namespace matrix::febio
