#pragma once

#include "core/validation/study.hpp"

namespace matrix::engine {

/// All mistakes and warnings of a study, also of its shape, and tools that are missing. Solves nothing.
Outcome<std::vector<validation::Mistake>> check_study(const std::filesystem::path& file,
                                                      const validation::Surroundings& project = {});

/// Tools that every study needs and that are missing or do not start.
std::vector<validation::Mistake> check_tools();

}  // namespace matrix::engine
