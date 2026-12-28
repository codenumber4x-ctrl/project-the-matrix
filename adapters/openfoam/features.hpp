#pragma once

#include <filesystem>

#include "adapters/contract/adapter.hpp"

namespace matrix::openfoam {

/// Kinds of features, as they appear in our list.
namespace kinds {
inline constexpr const char* kCondition = "boundary condition";
inline constexpr const char* kTurbulence = "turbulence model";
inline constexpr const char* kFluid = "viscosity model";
inline constexpr const char* kFunction = "function object";
inline constexpr const char* kSource = "source";
inline constexpr const char* kTime = "time scheme";
inline constexpr const char* kGradient = "gradient scheme";
inline constexpr const char* kCarrying = "convection scheme";
inline constexpr const char* kInterpolation = "interpolation scheme";
inline constexpr const char* kLaplacian = "laplacian scheme";
inline constexpr const char* kNormal = "normal gradient scheme";
inline constexpr const char* kDistance = "wall distance";
inline constexpr const char* kEquations = "equation solver";
inline constexpr const char* kPreconditioner = "preconditioner";
inline constexpr const char* kSmoother = "smoother";
inline constexpr const char* kProgram = "program";
}  // namespace kinds

/// Asks OpenFOAM's own programs for all names. When a name is wrong, they answer with every name that would
/// be right, so a tiny case with one wrong name after another gives the lists that have no command of their
/// own. Help and settings come from the heads of the files that belong to the installed version.
Outcome<std::vector<Json>> ask_features(const std::filesystem::path& bin,
                                        const std::filesystem::path& scratch);

/// The names in "Valid ... types :  64 ( Gamma GammaV )", or in the lists of the -list options.
std::vector<std::string> names_in(const std::string& printed);

/// Settings from the table in the head of a file: name, type, standard, needed, and help.
std::vector<Json> settings_in(const std::string& header);
/// The first part of its description, in one line.
std::string help_in(const std::string& header);

}  // namespace matrix::openfoam
