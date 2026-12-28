#pragma once

#include <filesystem>
#include <vector>

#include "adapters/contract/job_tool.hpp"
#include "engine/process/process.hpp"

namespace matrix::openfoam {

/// The program that every flow needs. Its folder holds all others.
inline constexpr const char* kFirstProgram = "blockMesh";
inline constexpr const char* kGet = "pixi run -e openfoam openfoam";

/// What OpenFOAM's programs need to find each other, from the folder that holds bin. No script of the
/// package is run for it.
std::vector<std::string> environment_of(const std::filesystem::path& bin);

/// One program of OpenFOAM on one case. Code in a case, such as #calc or a coded condition, is refused, so
/// that a case from someone else cannot run commands here.
struct Task {
    std::filesystem::path bin;
    std::filesystem::path case_folder;
    std::filesystem::path messages;  ///< new ones are added at its end
    adapters::Limits limits{};
};
/// Waits. When it fails, E-TOOL says what OpenFOAM printed as its reason.
Outcome<double> run_task(const Task& task, const std::string& program,
                         const std::vector<std::string>& arguments = {});
/// The same in several processes that share the work.
Outcome<double> run_shared(const Task& task, const std::string& program);

/// OpenFOAM's own reason, from what it printed, in one line. Empty if it named none.
std::string reason_in(const std::string& messages);

/// Shapes, then cells, then a check that the parts are in them. Gives the seconds.
Outcome<double> make_cells(const Task& task, bool has_parts);

}  // namespace matrix::openfoam
