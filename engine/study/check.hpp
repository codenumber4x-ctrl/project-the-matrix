#pragma once

#include "core/validation/study.hpp"

namespace matrix::engine {

/// All mistakes and warnings of a study, also of its shape, and tools that are missing. Solves nothing.
Outcome<std::vector<validation::Mistake>> check_all(const std::filesystem::path& file,
                                                    const validation::Surroundings& project = {});

/// Tools that every study needs and that are missing or do not start.
std::vector<validation::Mistake> check_tools();

/// The exact source that a tool was built from. "unknown" for a user's own copy.
Outcome<std::string> version_of(const std::string& tool);

}  // namespace matrix::engine
