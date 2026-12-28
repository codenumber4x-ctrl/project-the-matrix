#pragma once

#include "engine/study/answer.hpp"
#include "engine/study/mesh.hpp"
#include "engine/study/prepare.hpp"

namespace matrix::engine {

/// A finished run, in SI units.
struct FinishedRun {
    std::filesystem::path folder;
    geometry::Mesh mesh;
    std::vector<geometry::Point> fibres;  ///< for each element. Empty: no muscle
    Answer solved;
    std::vector<double> von_mises_Pa;  ///< for each element
    Json summary;                      ///< the same as summary.json
};

/// Meshes the part, solves, and writes the results into the folder of the run. When it fails, the reason is
/// also in error.json there. `stop` ends it between two steps, and engine::end_programs ends the program of
/// a step: that writes no error.json. When the study asks to save, all moments that were finished are kept
/// then too.
Outcome<FinishedRun> run_study(Prepared prepared, const Tell& tell, const std::atomic<bool>& stop);

}  // namespace matrix::engine
