#pragma once

#include <atomic>
#include <functional>

#include "core/geometry/shapes.hpp"
#include "core/validation/study.hpp"

namespace matrix::engine {

/// How far a run is: its step, mesh, fibres, solve, or save, the share of that step from 0 to 1, or below 0
/// if that is not known, and a text for people.
using Tell = std::function<void(const std::string& step, double share, const std::string& text)>;

struct RunMesh {
    geometry::Mesh mesh;
    Json facts;                     ///< for summary.json
    std::optional<double> seconds;  ///< empty for a finished mesh
    std::vector<validation::Mistake> warnings;
};

/// Makes the mesh of a study, or reads the finished one it names. A copy is kept in `folder`. The size that
/// was used is then in the study.
Outcome<RunMesh> get_mesh(validation::Study& study, const std::filesystem::path& folder, const Tell& tell,
                          const std::atomic<bool>& stop);

}  // namespace matrix::engine
