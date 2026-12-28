#pragma once

#include "core/results/reader.hpp"

namespace matrix::results {

/// Which settings differ between two runs, and how much the results do. Each entry of `settings` has a name,
/// and both values. `fields` is filled only for runs on the same mesh.
Outcome<Json> compare_runs(const Run& a, const Run& b);

/// Can this result be trusted? Each check has a name, passed (or null when it cannot be told), and a text.
Json check_run(const Run& run);

}  // namespace matrix::results
