#pragma once

#include <optional>

#include "core/validation/study.hpp"

namespace matrix::engine {

/// All mistakes and warnings of a study, also of its shape, and tools that are missing. Solves nothing.
Outcome<std::vector<validation::Mistake>> check_study(const std::filesystem::path& file,
                                                      const validation::Surroundings& project = {});

/// What only the adapter of a solver can check: the parts of a study in the words of that solver.
using RawCheck = std::optional<Problem> (*)(const Json& raw);
void add_raw_check(const std::string& solver, RawCheck check);

/// Tools that every study needs and that are missing or do not start.
std::vector<validation::Mistake> check_tools();

}  // namespace matrix::engine
