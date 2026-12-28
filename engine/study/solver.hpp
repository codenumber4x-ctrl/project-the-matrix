#pragma once

#include <array>
#include <vector>

#include "core/results/balance.hpp"
#include "engine/process/process.hpp"

/// What a study asks of a solver. Each adapter of a solver answers with one entry, so another solver needs no
/// change here.
namespace matrix::engine {

struct SolverInput {
    const validation::Study& study;
    const geometry::Mesh& mesh;
    const results::Regions& regions;
    const std::vector<geometry::Point>& fibres;  ///< one direction for each element. Empty: no muscle
    const Json& settings;                        ///< of the solver, changed by the project
};

struct SolverAnswer {
    std::vector<geometry::Point> move_m;           ///< for each point
    std::vector<geometry::Point> reaction_N;       ///< for each point, zero where nothing holds it
    std::vector<std::array<double, 6>> stress_Pa;  ///< for each element, Cauchy: xx yy zz xy yz xz
    std::vector<double> volume_ratio;              ///< for each element
    double rounding_N = 0.0;                       ///< forces below this are only rounding
    double seconds = 0.0;
};

struct Solver {
    /// What only the adapter can check: parts in the words of the solver, and whether a run in `folder` fits
    /// on this computer. It gets only studies without other mistakes.
    std::vector<validation::Mistake> (*check)(const validation::Study& study,
                                              const std::filesystem::path& folder);
    /// Settings of the solver that this project changed.
    Outcome<Json> (*settings)(const std::filesystem::path& project);
    /// Files stay in `folder`. The messages of the solver go to messages.txt there.
    Outcome<SolverAnswer> (*solve)(const SolverInput& input, const std::filesystem::path& folder,
                                   Seconds limit);
};

/// An adapter adds its solver when the program starts.
void add_solver(const std::string& name, const Solver& solver);
/// Null if there is none of this name.
const Solver* find_solver(const std::string& name);

}  // namespace matrix::engine
