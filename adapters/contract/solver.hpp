#pragma once

#include <map>
#include <memory>
#include <optional>
#include <string_view>
#include <vector>

#include "adapters/contract/job_tool.hpp"
#include "core/geometry/mesh/cells.hpp"
#include "core/geometry/mesh/store.hpp"
#include "core/geometry/selection/region.hpp"
#include "core/results/balance.hpp"
#include "core/validation/study.hpp"

namespace matrix::adapters {

/// What a solver can do, in the words of a study. A study that asks for more is refused before it runs, with
/// a list of what does not fit.
struct SolverAbilities {
    std::vector<std::string> physics;     ///< such as structure or flow
    std::vector<std::string> models;      ///< of materials, such as neo-Hookean
    std::vector<std::string> conditions;  ///< kinds, such as hold, move, and load
    bool can_go_on = false;               ///< from the last moment it saved
    bool makes_own_mesh = false;          ///< then SolverStep::mesh and regions are empty
};

/// One step of a study, in our own words and in SI units. Only `study.raw` and `settings` are in the words of
/// the tool.
struct SolverStep {
    const validation::Study& study;
    const geometry::Mesh& mesh;
    const results::Regions& regions;             ///< points of each region of the study
    const std::vector<geometry::Point>& fibres;  ///< one direction for each element. Empty: none
    Json settings = Json::object();              ///< of the tool, changed by the project
    /// Of a study with a list of parts. `mesh` is then the joined one.
    const geometry::JoinedParts* parts = nullptr;
};

/// Names of fields that our own checks and pictures look for. Any other field may be there too.
namespace field_names {
inline constexpr const char* kMovement = "movement (m)";     ///< at points
inline constexpr const char* kReaction = "reaction (N)";     ///< at points, zero where nothing holds them
inline constexpr const char* kStress = "stress (Pa)";        ///< in elements, Cauchy: xx yy zz xy yz xz
inline constexpr const char* kVolumeRatio = "volume ratio";  ///< in elements
}  // namespace field_names

/// Numbers over time, such as the force on the part. The engine writes tables/NAME.csv in the folder of the
/// run.
struct SolverTable {
    std::string name;
    std::vector<std::string> columns;  ///< with units. The first one is the time, or the number of the round
    std::vector<std::vector<double>> rows;
};

/// Results of any solver, in SI units. The name of a field holds its unit.
struct SolverResults {
    struct Moment {
        double time_s = 0.0;
        std::vector<geometry::Field> fields;
    };
    std::vector<Moment> moments;              ///< in the order of time. The last one is the end of the run
    std::optional<geometry::Mesh> mesh;       ///< only if the solver used another one than it was given
    std::optional<geometry::CellMesh> cells;  ///< in place of a mesh of four-sided elements
    std::vector<SolverTable> tables;
    double rounding_N = 0.0;  ///< forces below this are only rounding. 0: not known
};

/// How far a solver is.
struct SolverProgress {
    std::optional<double> share;  ///< of the step, from 0 to 1, if the messages say so
    /// The newest numbers with their names, for plots while it runs. The first one is the time or the round.
    std::vector<std::pair<std::string, double>> values;
};

/// A solver of one or more kinds of physics. All its files stay in the folder of the run, and everything that
/// it prints goes to messages.txt there. The engine calls check, write_input, start, and read_results in this
/// order, in a process of its own, and asks progress from another thread.
class Solver : public JobTool {
  public:
    static constexpr const char* kMessages = "messages.txt";

    [[nodiscard]] virtual SolverAbilities abilities() const = 0;

    /// What only this tool can check: `study.raw`, and whether a run in `folder` fits on this computer. It
    /// gets only studies without other mistakes, and changes nothing.
    [[nodiscard]] virtual std::vector<validation::Mistake> check(
        const validation::Study& study, const std::filesystem::path& folder) const = 0;
    /// Writes the tool's own files. Gives their names, to be kept with the results.
    [[nodiscard]] virtual Outcome<std::vector<std::string>> write_input(
        const SolverStep& step, const std::filesystem::path& folder) const = 0;
    /// Runs the tool on these files, and waits. Gives the seconds it took. When it fails, the problem says in
    /// our words why, and what to do.
    [[nodiscard]] virtual Outcome<double> start(const SolverStep& step, const std::filesystem::path& folder,
                                                const Limits& limits) const = 0;
    /// The same, from the last moment that was saved in `folder`. Only for those that can.
    [[nodiscard]] virtual Outcome<double> go_on(const SolverStep& step, const std::filesystem::path& folder,
                                                const Limits& limits) const;
    /// Reads new messages, which may be cut anywhere.
    [[nodiscard]] virtual SolverProgress progress(std::string_view messages) const = 0;
    /// All moments that are finished in `folder`, also when the solver failed, was stopped, or is still at
    /// work. Without a word of its own, a solver has them only at the end.
    [[nodiscard]] virtual SolverResults saved_moments(const SolverStep& step,
                                                      const std::filesystem::path& folder) const;
    /// Never takes files that end too early for a result.
    [[nodiscard]] virtual Outcome<SolverResults> read_results(const SolverStep& step,
                                                              const std::filesystem::path& folder) const = 0;
};

/// The first one added is the standard.
void add_solver(std::shared_ptr<const Solver> solver);
std::vector<std::shared_ptr<const Solver>> list_solvers();
/// The standard one if the name is empty. E-INPUT names the ones there are.
Outcome<std::shared_ptr<const Solver>> find_solver(const std::string& name);

/// What this study asks for and this solver cannot do. When the user swaps the solver, nothing of the study
/// is lost, and this is the list to show.
std::vector<validation::Mistake> does_not_fit(const validation::Study& study, const Solver& solver);

}  // namespace matrix::adapters
