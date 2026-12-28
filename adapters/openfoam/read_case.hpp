#pragma once

#include <optional>

#include "adapters/contract/solver.hpp"
#include "adapters/openfoam/flow_case.hpp"

namespace matrix::openfoam {

/// Patch by patch, the faces of the mesh that belong to it. They come after all inner faces.
struct PatchFaces {
    std::string word;
    std::size_t first = 0, count = 0;
};
struct CaseMesh {
    geometry::CellMesh cells;
    std::vector<PatchFaces> patches;
};
Outcome<CaseMesh> read_case_mesh(const std::filesystem::path& case_folder);

/// Times after 0 that were saved completely, in order, with the names of their folders. A folder that was cut
/// off by a stop is left out.
struct SavedTime {
    double time = 0.0;
    std::filesystem::path folder;
};
std::vector<SavedTime> saved_times(const std::filesystem::path& case_folder);
/// Removes those that were cut off, so that the solver does not start from them.
void remove_cut_times(const std::filesystem::path& case_folder);

/// Moments, cells, and tables: what flows through each side, the heat, the forces, and the residuals.
Outcome<adapters::SolverResults> read_flow(const FlowCase& flow, const std::filesystem::path& run_folder);

/// Numbers that OpenFOAM printed. A line "Goal = 0.5" of ours tells where the run ends.
struct Printed {
    struct Row {
        double time = 0.0;
        std::vector<std::pair<std::string, double>> values;  ///< the first residual of each equation
    };
    std::vector<Row> rows;  ///< finished ones, and the one it works on
    std::optional<double> goal;
};
Printed read_messages(std::string_view text);

/// Reads the numbers of one table that OpenFOAM saved. Its own heads start with #.
std::vector<std::vector<double>> read_numbers(const std::string& text);

}  // namespace matrix::openfoam
