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
    bool makes_own_mesh = false;  ///< the solver does. Then there are no regions by length and no fibres
    geometry::Point long_axis{};
    results::Regions regions;
};

/// The text of summary.json: where the result comes from, the main numbers, and why not to trust them.
Json summary_of(const Prepared& prepared, const FinishedRun& run, const RunFacts& facts,
                const results::Balance& balance, const adapters::SolverResults& results);

}  // namespace matrix::engine
