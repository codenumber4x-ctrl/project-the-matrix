#pragma once

#include "adapters/contract/solver.hpp"
#include "core/geometry/selection/region.hpp"

/// What a run does otherwise for a study with a list of parts.
namespace matrix::engine {

/// Reads the mesh of each part and its named regions, and joins them.
Outcome<geometry::JoinedParts> load_parts(const validation::Setup& setup);

/// Whether all forces from outside add up to zero at the end. Empty `passed` when something acts whose force
/// is not known here: a rigid part that is held, a feature of a tool, or mass that resists.
results::Balance balance_of(const validation::Setup& setup, const geometry::JoinedParts& parts,
                            const std::vector<geometry::Point>& move_m,
                            const std::vector<geometry::Point>& reaction_N, double rounding_N);

/// The force on each held place over time.
std::optional<adapters::SolverTable> forces_over_time(const validation::Setup& setup,
                                                      const geometry::JoinedParts& parts,
                                                      const adapters::SolverResults& results);

}  // namespace matrix::engine
