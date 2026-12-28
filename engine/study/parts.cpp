#include "engine/study/parts.hpp"

#include <algorithm>
#include <cmath>
#include <format>
#include <limits>
#include <set>

#include "core/files/atomic_write.hpp"
#include "core/files/yaml.hpp"

namespace matrix::engine {
namespace {

using geometry::JoinedParts;
using geometry::Point;
using validation::Setup;
using validation::SetupCondition;

Outcome<geometry::NamedRegion> load_region(const validation::SetupRegion& region) {
    const auto text = files::read_all(region.file);
    if (!text) return text.problem();
    const auto content = yaml::read(text.value(), region.file.filename().string());
    if (!content) return content.problem();
    auto read = geometry::read_region(content.value());
    if (read) read.value().name = region.name;  // it may have a new name in the project
    return read;
}

/// The conditions of the last step, and the step in which each one begins.
std::vector<std::pair<const SetupCondition*, std::size_t>> at_the_end(const Setup& setup) {
    std::vector<std::pair<const SetupCondition*, std::size_t>> all;
    const auto last = setup.steps.size() - 1;
    for (const auto& one : setup.conditions) all.emplace_back(&one, 0);
    for (const auto& one : setup.steps[last].conditions) all.emplace_back(&one, last);
    return all;
}

bool is_on_rigid(const Setup& setup, const std::string& where) {
    const auto region = std::ranges::find(setup.regions, where, &validation::SetupRegion::name);
    return std::ranges::any_of(setup.parts, [&](const auto& part) {
        return part.rigid && (region != setup.regions.end() ? region->part == part.item : part.name == where);
    });
}

/// Pressing on faces that have moved.
Point pressing(const JoinedParts& parts, const std::string& where, const std::vector<Point>& move_m,
               double pressure_Pa) {
    Point sum{};
    for (const auto& face : parts.places.at(where).faces) {
        std::array<Point, 3> at{};
        for (std::size_t i = 0; i < 3; ++i) {
            const auto point = static_cast<std::size_t>(face[i]);
            at[i] = parts.mesh.points[point] + move_m[point];
        }
        sum = sum - (0.5 * pressure_Pa) * geometry::cross(at[1] - at[0], at[2] - at[0]);
    }
    return sum;
}

}  // namespace

Outcome<JoinedParts> load_parts(const Setup& setup) {
    std::vector<geometry::PartToJoin> all;
    for (const auto& part : setup.parts) {
        const auto unit = units::parse_unit(part.mesh_unit);
        if (!unit) return unit.problem();
        auto mesh = geometry::read_mesh(part.mesh_file, unit.value());
        if (!mesh) return mesh.problem();
        geometry::PartToJoin one{part.name, std::move(mesh.value()), {}};
        for (const auto& region : setup.regions) {
            if (region.part != part.item) continue;
            auto read = load_region(region);
            if (!read) return read.problem();
            one.regions.push_back(std::move(read.value()));
        }
        all.push_back(std::move(one));
    }
    return geometry::join_parts(std::move(all));
}

results::Balance balance_of(const Setup& setup, const JoinedParts& parts, const std::vector<Point>& move_m,
                            const std::vector<Point>& reaction_N, double rounding_N) {
    results::Balance balance;
    balance.rounding_N = rounding_N;
    const auto conditions = at_the_end(setup);
    const bool known = !setup.steps.back().dynamic && setup.steps.back().physics == "structure" &&
                       std::ranges::all_of(conditions, [&](const auto& pair) {
                           const auto& one = *pair.first;
                           if (!one.tools.empty() || one.kind == "gravity") return false;
                           if (one.kind == "contact" || one.kind == "spring") return true;
                           return std::ranges::none_of(
                               one.where, [&](const auto& where) { return is_on_rigid(setup, where); });
                       });
    if (!known || reaction_N.empty()) return balance;
    Point left{};
    double through = 0.0, all = 0.0;
    const auto add = [&](const Point& force) {
        left = left + force;
        through += 0.5 * geometry::length(force);
    };
    Point held{};
    for (const auto& force : reaction_N) {
        held = held + force;
        all += geometry::length(force);
    }
    add(held);
    // Held and moved places can push against each other. Then the whole is zero, but a force goes through.
    double between = 0.0;
    for (const auto& [one, first] : conditions) {
        if (one->kind != "hold" && one->kind != "move") continue;
        for (const auto& where : one->where) {
            const auto place = parts.places.find(where);
            if (place == parts.places.end()) continue;
            Point here{};
            for (const auto point : place->second.points) {
                here = here + reaction_N[static_cast<std::size_t>(point)];
            }
            between = std::max(between, geometry::length(here));
        }
    }
    const double end = setup.end_s();
    for (const auto& [one, first] : conditions) {
        const double share = setup.share_at(*one, first, end);
        for (const auto& where : one->where) {
            if (one->kind == "load") add(share * Point{one->value[0], one->value[1], one->value[2]});
            if (one->kind == "pressure") add(pressing(parts, where, move_m, share * one->value[0]));
        }
    }
    through = std::max(through, between);
    balance.through_N = through;
    // The numbers of a solver may be short ones, with seven digits.
    balance.rounding_N += all * std::numeric_limits<float>::epsilon();
    const double rest = geometry::length(left);
    if (through > balance.rounding_N) balance.force_left_over = rest / through;
    balance.passed = rest <= results::kBalanceLimit * through + balance.rounding_N;
    return balance;
}

std::optional<adapters::SolverTable> forces_over_time(const Setup& setup, const JoinedParts& parts,
                                                      const adapters::SolverResults& results) {
    std::vector<std::string> places;
    const auto note = [&](const std::vector<SetupCondition>& list) {
        for (const auto& one : list) {
            if (one.kind != "hold" && one.kind != "move") continue;
            for (const auto& where : one.where) {
                if (std::ranges::find(places, where) == places.end()) places.push_back(where);
            }
        }
    };
    note(setup.conditions);
    for (const auto& step : setup.steps) note(step.conditions);
    if (places.empty()) return std::nullopt;
    adapters::SolverTable table{"forces", {"time (s)"}, {}};
    for (const auto& where : places) {
        for (const char axis : {'x', 'y', 'z'}) {
            table.columns.push_back(std::format("force on {} along {} (N)", where, axis));
        }
    }
    for (const auto& moment : results.moments) {
        const auto field =
            std::ranges::find(moment.fields, adapters::field_names::kReaction, &geometry::Field::name);
        if (field == moment.fields.end()) return std::nullopt;
        std::vector<double> row{moment.time_s};
        for (const auto& where : places) {
            Point sum{};
            for (const auto point : parts.places.at(where).points) {
                for (std::size_t axis = 0; axis < 3; ++axis) {
                    sum[axis] += field->values[3 * static_cast<std::size_t>(point) + axis];
                }
            }
            row.insert(row.end(), sum.begin(), sum.end());
        }
        table.rows.push_back(std::move(row));
    }
    return table;
}

}  // namespace matrix::engine
