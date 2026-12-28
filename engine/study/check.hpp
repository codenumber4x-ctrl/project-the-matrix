#pragma once

#include "core/validation/study.hpp"

namespace matrix::engine {

/// All mistakes and warnings of a study, also of its shape, and tools that are missing. Solves nothing.
Outcome<std::vector<validation::Mistake>> check_study(const std::filesystem::path& file,
                                                      const validation::Surroundings& project = {});

/// What only the adapter of a solver can check: parts in the words of that solver, and whether the study fits
/// on this computer. It gets only studies without other mistakes.
using SolverCheck = std::vector<validation::Mistake> (*)(const validation::Study& study);
void add_solver_check(const std::string& solver, SolverCheck check);

/// Tools that every study needs and that are missing or do not start.
std::vector<validation::Mistake> check_tools();

}  // namespace matrix::engine
