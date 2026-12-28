#pragma once

#include <optional>

#include "adapters/contract/solver.hpp"

namespace matrix::engine {

inline constexpr const char* kResult = "result.vtu";  ///< the end of the run
inline constexpr const char* kMoments = "moments";    ///< a folder with the moments before it
inline constexpr const char* kSeries = "result.pvd";  ///< the list of all of them, with their times

/// Writes one .vtu file for each moment, and tables/NAME.csv for each table. Gives the names of the files. A
/// run with one moment has only result.vtu. When the run did not reach its end, all moments go into the
/// folder of moments, so that nobody takes the last one for the end.
Outcome<std::vector<std::string>> keep_moments(const adapters::SolverResults& results,
                                               const geometry::Mesh& mesh,
                                               const std::vector<geometry::Point>& fibres,
                                               const std::filesystem::path& folder, bool reached_end);

}  // namespace matrix::engine
