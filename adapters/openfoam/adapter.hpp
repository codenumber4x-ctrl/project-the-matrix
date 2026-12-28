#pragma once

#include <memory>
#include <vector>

#include "adapters/contract/adapter.hpp"
#include "adapters/contract/solver.hpp"

/// Air, water, and heat. OpenFOAM is GPL, so only its own programs are started, and only files are shared.
namespace matrix::openfoam {

/// OpenFOAM with all that it can do: its own programs say which conditions, models, schemes, and solvers of
/// equations there are.
std::shared_ptr<const adapters::Adapter> make_adapter();

/// The solver of a study of a flow.
std::shared_ptr<const adapters::Solver> make_solver();

/// Types in the study's own OpenFOAM words that OpenFOAM does not have, with the name that was probably
/// meant.
std::vector<Problem> check_words(const validation::Study& study);

}  // namespace matrix::openfoam
