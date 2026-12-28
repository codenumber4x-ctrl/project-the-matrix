#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "core/geometry/shapes.hpp"
#include "core/validation/study.hpp"

namespace matrix::results {

/// Numbers of the points in each region of a study.
using Regions = std::map<std::string, std::vector<std::int32_t>>;

inline constexpr double kBalanceLimit = 1e-6;  ///< of the largest force. FEBio itself is told to reach 1e-9

struct Balance {
    double through_N = 0.0;  ///< the largest force through the part
    /// What is left, as a share of that force, and of that force times the length of the part. Empty if no
    /// force acts, because rounding would then be compared with rounding.
    std::optional<double> force_left_over, moment_left_over;
    double rounding_N = 0.0;     ///< forces below this are only rounding
    std::optional<bool> passed;  ///< empty if the study acts on the part in the words of the solver
};

/// Loads and reactions together must give no force and no moment, in the moved shape. `move_m` and
/// `reaction_N` have one row for each point.
Balance force_balance(const validation::Study& study, const Regions& regions,
                      const std::vector<geometry::Point>& points, const std::vector<geometry::Point>& move_m,
                      const std::vector<geometry::Point>& reaction_N, double rounding_N);

Json as_json(const Balance& balance);

}  // namespace matrix::results
