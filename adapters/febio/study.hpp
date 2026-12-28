#pragma once

#include "adapters/contract/solver.hpp"

namespace matrix::febio {

/// FEBio as the solver of a study.
std::shared_ptr<const adapters::Solver> make_solver();

}  // namespace matrix::febio
