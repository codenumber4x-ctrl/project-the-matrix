#pragma once

#include "core/validation/study.hpp"

namespace matrix::engine {

/// All mistakes and warnings of a study, also of its shape, and tools that are missing. Solves nothing.
Outcome<std::vector<validation::Mistake>> check_all(const std::filesystem::path& file,
                                                    const validation::Surroundings& project = {});

/// The mesher and the solver of a study, or the standard ones, if they are missing or do not start.
std::vector<validation::Mistake> check_tools(const validation::Study& study = {});

/// What the solver of a study cannot do, or finds wrong. Only for studies without other mistakes.
std::vector<validation::Mistake> check_solver(const validation::Study& study,
                                              const std::filesystem::path& folder);

}  // namespace matrix::engine
