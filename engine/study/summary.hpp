#pragma once

#include "engine/study/study.hpp"

namespace matrix::engine {

/// What a run notes on its way, for its summary.
struct RunFacts {
    Json inputs = Json::object();   ///< fingerprint of each file
    Json outputs = Json::object();  ///< fingerprint of each file
    Json seconds = Json::object();  ///< of each step
    Json mesh = Json::object();
    std::vector<validation::Mistake> mesh_warnings;
    geometry::Point long_axis{};
    results::Regions regions;
};

/// For each element, from its stress xx yy zz xy yz xz.
std::vector<double> von_mises(const std::vector<std::array<double, 6>>& stress_Pa);

/// All fields of a run, for its .vtu file.
std::vector<geometry::Field> fields_of(const FinishedRun& run);

/// The text of summary.json: where the result comes from, the main numbers, and why not to trust them.
Json summary_of(const Prepared& prepared, const FinishedRun& run, const RunFacts& facts,
                const results::Balance& balance);

}  // namespace matrix::engine
