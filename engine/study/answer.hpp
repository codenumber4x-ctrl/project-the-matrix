#pragma once

#include <array>
#include <vector>

#include "adapters/contract/solver.hpp"

namespace matrix::engine {

/// What moved, pulled, and stretched at the end of a run. All lists are empty for a physics without it.
struct Answer {
    std::vector<geometry::Point> move_m;           ///< for each point
    std::vector<geometry::Point> reaction_N;       ///< for each point, zero where nothing holds it
    std::vector<std::array<double, 6>> stress_Pa;  ///< for each element, Cauchy: xx yy zz xy yz xz
    std::vector<double> volume_ratio;              ///< for each element
    double rounding_N = 0.0;                       ///< forces below this are only rounding
};

/// Finds them by the names in adapters::field_names.
Answer answer_of(const adapters::SolverResults& results);

/// For each element, from its stress.
std::vector<double> von_mises(const std::vector<std::array<double, 6>>& stress_Pa);

/// The fields of one moment for a .vtu file: those of the solver, and what we work out from them.
std::vector<geometry::Field> with_our_own(std::vector<geometry::Field> fields,
                                          const std::vector<geometry::Point>& fibres);

}  // namespace matrix::engine
