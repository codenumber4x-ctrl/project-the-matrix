#pragma once

#include "adapters/contract/tools.hpp"

namespace matrix::adapters {

/// Each tool that comes with the program, with its card and its feature list.
const std::vector<Tool>& bundled_tools();

/// Puts each tool in the lists of the jobs that it can do. Safe to call again.
void register_jobs();

}  // namespace matrix::adapters
