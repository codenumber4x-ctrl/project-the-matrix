#include "engine/study/summary.hpp"

#include <algorithm>
#include <cmath>
#include <format>
#include <numeric>
#include <set>

#include "core/geometry/mesh/quality.hpp"
#include "core/geometry/mesh/strain.hpp"
#include "core/results/origin.hpp"

namespace matrix::engine {
namespace {

using geometry::Point;
using validation::Study;

Point sum_at(const std::vector<Point>& rows, const std::vector<std::int32_t>& places) {
    return std::accumulate(places.begin(), places.end(), Point{}, [&](const Point& sum, std::int32_t place) {
        return sum + rows[static_cast<std::size_t>(place)];
    });
}

/// The value that this share of all values lies below, between the two nearest ones.
double value_at_share(std::vector<double> values, double share) {
    std::ranges::sort(values);
    const double place = share * static_cast<double>(values.size() - 1);
    const auto before = static_cast<std::size_t>(place);
    const auto after = std::min(before + 1, values.size() - 1);
    return std::lerp(values[before], values[after], place - static_cast<double>(before));
}

/// The part of the volume that grew or shrank by more than a tenth.
double share_of_changed_volume(const FinishedRun& run) {
    double changed = 0.0, all = 0.0;
    for (std::size_t i = 0; i < run.mesh.tets.size(); ++i) {
        const double volume_m3 = geometry::volume_of(run.mesh, i);
        all += volume_m3;
        if (std::abs(run.solved.volume_ratio[i] - 1.0) > 0.1) changed += volume_m3;
    }
    return changed / all;
}

Json numbers_of(const FinishedRun& run, const Study& study, const results::Regions& regions) {
    const auto& [move_m, reaction_N, stress_Pa, volume_ratio, rounding_N] = run.solved;
    const auto most_moved = std::ranges::max_element(move_m, {}, geometry::length);
    const auto [smallest, largest] = std::ranges::minmax(volume_ratio);
    std::set<std::string> held, loaded;
    for (const auto& one : study.conditions) (one.kind == "load" ? loaded : held).insert(one.where);
    Json movements = Json::object(), forces = Json::object();
    for (const auto& name : loaded) {
        const auto& points = regions.at(name);
        movements[name] = (1.0 / static_cast<double>(points.size())) * sum_at(move_m, points);
    }
    for (const auto& name : held) forces[name] = sum_at(reaction_N, regions.at(name));
    return {{"largest_movement_m", geometry::length(*most_moved)},
            {"largest_movement_at_m", run.mesh.points[static_cast<std::size_t>(most_moved - move_m.begin())]},
            {"movement_of_loaded_regions_m", movements},
            {"force_on_held_regions_N", forces},
            {"largest_von_mises_Pa", std::ranges::max(run.von_mises_Pa)},
            {"von_mises_of_99_percent_of_elements_below_Pa", value_at_share(run.von_mises_Pa, 0.99)},
            {"volume_ratio_smallest", smallest},
            {"volume_ratio_largest", largest},
            {"share_of_volume_changed_by_over_10_percent", share_of_changed_volume(run)}};
}

/// For a physics without movement: how low and high each field goes at the end.
Json ranges_of(const adapters::SolverResults& results) {
    Json ranges = Json::object();
    if (results.moments.empty()) return ranges;
    for (const auto& field : results.moments.back().fields) {
        if (field.values.empty()) continue;
        const auto [smallest, largest] = std::ranges::minmax(field.values);
        ranges[field.name] = {{"smallest", smallest}, {"largest", largest}};
    }
    return ranges;
}

/// Where the material was used beyond what its values stand for: the worst place on one side.
std::string outside_note(const FinishedRun& run, const Study& study, std::size_t worst, double strain,
                         std::ptrdiff_t bad) {
    const auto [low, high] = *study.valid_strain;
    Point middle{};
    for (const auto point : run.mesh.tets[worst]) {
        middle = middle + 0.25 * run.mesh.points[static_cast<std::size_t>(point)];
    }
    return std::format(
        "The material \"{}\" has a strain of {:.3g} in element {}, at {:.1f}, {:.1f}, {:.1f} mm, and its "
        "range is {:g} to {:g}. {} of {} elements are outside. Do not trust the stress there",
        study.material, strain, worst + 1, 1e3 * middle[0], 1e3 * middle[1], 1e3 * middle[2], low, high, bad,
        run.mesh.tets.size());
}

void add_outside_range(const FinishedRun& run, const Study& study, Json& notes) {
    if (!study.valid_strain) return;
    const auto strains = geometry::principal_strains(run.mesh, run.solved.move_m);
    const auto smallest = [](const auto& both) { return both[0]; };
    const auto largest = [](const auto& both) { return both[1]; };
    const auto number_of = [&](auto place) { return static_cast<std::size_t>(place - strains.begin()); };
    const auto [low, high] = *study.valid_strain;
    if (const auto bad = std::ranges::count_if(
            strains, [&](double x) { return x < low; }, smallest);
        bad > 0) {
        const auto worst = std::ranges::min_element(strains, {}, smallest);
        notes.push_back(outside_note(run, study, number_of(worst), smallest(*worst), bad));
    }
    if (const auto bad = std::ranges::count_if(
            strains, [&](double x) { return x > high; }, largest);
        bad > 0) {
        const auto worst = std::ranges::max_element(strains, {}, largest);
        notes.push_back(outside_note(run, study, number_of(worst), largest(*worst), bad));
    }
}

/// Everything that a reader should know before trusting the result.
Json warnings_of(const Prepared& prepared, const FinishedRun& run, const RunFacts& facts,
                 const results::Balance& balance, double changed_volume) {
    Json notes = Json::array();
    for (const auto* list : {&prepared.reading.problems, &facts.mesh_warnings}) {
        for (const auto& one : *list) {
            if (!one.stops) notes.push_back(as_text(one));
        }
    }
    notes.push_back(
        "This result was not compared with a measurement. Use it to see how the program works, "
        "not to judge a body");
    if (!run.solved.move_m.empty()) add_outside_range(run, prepared.reading.study, notes);
    if (run.solved.move_m.empty()) {
        notes.push_back("Nothing moves in this study, so there was no balance of forces to judge");
    } else if (!balance.passed) {
        notes.push_back(
            "The study holds or loads the part in the words of the solver, so the balance of "
            "forces was not judged");
    } else if (!balance.force_left_over) {
        notes.push_back("No force acts on the part. What is left is rounding");
    }
    if (changed_volume > 0.0) {
        notes.push_back(
            std::format("{:.2g} % of the volume grew or shrank by more than a tenth, which bone "
                        "and muscle do not do. Do not trust the stress there",
                        100.0 * changed_volume));
    }
    return notes;
}

Json times_of(const adapters::SolverResults& results) {
    Json times = Json::array();
    for (const auto& moment : results.moments) times.push_back(moment.time_s);
    return times;
}

}  // namespace

Json summary_of(const Prepared& prepared, const FinishedRun& run, const RunFacts& facts,
                const results::Balance& balance, const adapters::SolverResults& results) {
    const auto& study = prepared.reading.study;
    const bool moved = !run.solved.move_m.empty();
    const auto numbers = moved ? numbers_of(run, study, facts.regions) : ranges_of(results);
    const double changed_volume =
        moved ? numbers["share_of_volume_changed_by_over_10_percent"].get<double>() : 0.0;
    Json regions = Json::object();
    for (const auto& [name, shares] : study.regions) {  // in the order of the study
        if (const auto found = facts.regions.find(name); found != facts.regions.end()) {
            regions[name] = {{"points", found->second.size()}};
        }
    }
    if (study.setup) {
        for (const auto& [name, points] : facts.regions) regions[name] = {{"points", points.size()}};
    }
    Json summary{{"format", 1}, {"study", study.name}};
    summary.update(results::record_origin(study, prepared.versions));
    summary.update({{"seconds", facts.seconds},
                    {"inputs_sha256", facts.inputs},
                    {"outputs_sha256", facts.outputs},
                    {"mesh", facts.mesh},
                    {"long_axis", facts.long_axis},
                    {"regions", regions},
                    {"results", numbers},
                    {"saved_times_s", times_of(results)},
                    {"balance", as_json(balance)},
                    {"warnings", warnings_of(prepared, run, facts, balance, changed_volume)}});
    return summary;
}

}  // namespace matrix::engine
