#include "core/results/balance.hpp"

#include <algorithm>

#include "core/files/contains.hpp"

namespace matrix::results {
namespace {

using geometry::Point;

Point sum_of(const std::vector<Point>& rows) {
    Point sum{};
    for (const auto& row : rows) sum = sum + row;
    return sum;
}

Point sum_at(const std::vector<Point>& rows, const std::vector<std::int32_t>& places) {
    Point sum{};
    for (const auto place : places) sum = sum + rows[static_cast<std::size_t>(place)];
    return sum;
}

/// Reactions and loads together, at each point.
std::vector<Point> outer_forces(const validation::Study& study, const Regions& regions,
                                std::vector<Point> forces) {
    for (const auto& one : study.conditions) {
        if (one.kind != "load") continue;
        const auto& points = regions.at(one.where);
        const auto each = (1.0 / static_cast<double>(points.size())) * Point{one.value};
        for (const auto point : points) {
            auto& force = forces[static_cast<std::size_t>(point)];
            force = force + each;
        }
    }
    return forces;
}

/// Around the middle of the points, where they are after the movement.
Point moment_of(const std::vector<Point>& points, const std::vector<Point>& move_m,
                const std::vector<Point>& forces) {
    const auto middle = (1.0 / static_cast<double>(points.size())) * (sum_of(points) + sum_of(move_m));
    Point moment{};
    for (std::size_t i = 0; i < points.size(); ++i) {
        moment = moment + cross(points[i] + move_m[i] - middle, forces[i]);
    }
    return moment;
}

/// Forces that the solver was given in its own words are not among those added up here.
bool knows_all_forces(const validation::Study& study) {
    if (!study.raw.is_object()) return true;
    return std::ranges::all_of(study.raw.items(), [](const auto& part) {
        return part.key() == "Control" || part.key() == "Material" || part.key() == "Output";
    });
}

}  // namespace

Balance force_balance(const validation::Study& study, const Regions& regions,
                      const std::vector<Point>& points, const std::vector<Point>& move_m,
                      const std::vector<Point>& reaction_N, double rounding_N) {
    const auto outer = outer_forces(study, regions, reaction_N);
    double all = 0.0;
    for (const auto& force : outer) all += length(force);
    double scale = 1e-6 * all;  // for parts that only push themselves
    for (const auto& one : study.conditions) {
        if (const auto region = regions.find(one.where); region != regions.end()) {
            scale = std::max(scale, length(sum_at(outer, region->second)));
        }
    }
    const double side = geometry::longest_side(points);
    const double force = length(sum_of(outer));
    const double moment = length(moment_of(points, move_m, outer));
    const double allowed = kBalanceLimit * scale + rounding_N;

    Balance balance{.through_N = scale,
                    .force_left_over = {},
                    .moment_left_over = {},
                    .rounding_N = rounding_N,
                    .passed = {}};
    if (scale > rounding_N) {
        balance.force_left_over = force / scale;
        balance.moment_left_over = moment / (scale * side);
    }
    if (knows_all_forces(study)) balance.passed = force <= allowed && moment <= allowed * side;
    return balance;
}

Json as_json(const Balance& balance) {
    const auto or_nothing = [](const auto& value) { return value ? Json(*value) : Json(); };
    return {{"force_through_the_part_N", balance.through_N},
            {"force_left_over", or_nothing(balance.force_left_over)},
            {"moment_left_over", or_nothing(balance.moment_left_over)},
            {"limit", kBalanceLimit},
            {"rounding_N", balance.rounding_N},
            {"passed", or_nothing(balance.passed)}};
}

}  // namespace matrix::results
