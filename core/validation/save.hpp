#pragma once

#include <vector>

namespace matrix::validation {

/// When a solver keeps its results. Without any of these, only the end is kept.
struct Save {
    int every_steps = 0;
    double every_s = 0.0;
    std::vector<double> at_s{};

    [[nodiscard]] bool is_set() const { return every_steps > 0 || every_s > 0.0 || !at_s.empty(); }
    /// All times to keep, in order, for steps of this length. The last one is the end.
    [[nodiscard]] std::vector<double> times(double step_s, double end_s) const;
};

}  // namespace matrix::validation
