#include <unistd.h>

#include <algorithm>
#include <cmath>
#include <format>
#include <fstream>

#include "adapters/contract/tools.hpp"
#include "adapters/openfoam/adapter.hpp"
#include "adapters/openfoam/dictionary.hpp"
#include "adapters/openfoam/read_case.hpp"
#include "adapters/openfoam/run.hpp"
#include "core/files/atomic_write.hpp"
#include "core/geometry/repair/find.hpp"

namespace fs = std::filesystem;

namespace matrix::openfoam {
namespace {

using adapters::Limits;
using adapters::SolverStep;
using Clock = std::chrono::steady_clock;

class FlowSolver : public adapters::Solver {
  public:
    [[nodiscard]] std::string name() const override { return "openfoam"; }
    [[nodiscard]] std::string label() const override { return "OpenFOAM"; }
    [[nodiscard]] std::string how_to_get() const override { return kGet; }
    [[nodiscard]] Outcome<fs::path> program() const override { return make_adapter()->program(); }

    [[nodiscard]] adapters::SolverAbilities abilities() const override {
        return {.physics = {kFlow, kFlowHeat},
                .models = {},
                .conditions = {"speed", "flow_rate", "pressure", "still", "slip", "temperature", "heat_flux",
                               "feature"},
                .can_go_on = true,
                .makes_own_mesh = true};
    }

    [[nodiscard]] std::vector<validation::Mistake> check(const validation::Study& study,
                                                         const fs::path& folder) const override {
        auto found = check_flow(study);
        if (!found.empty()) return found;
        const auto flow = flow_case_of(study);
        if (!flow) return {as_mistake(flow.problem(), "parts")};
        for (const auto& skin : flow.value().skins) {
            const auto holes = geometry::find_problems(skin.surface).open_edges;
            if (holes == 0 || study.allow_holes) continue;
            found.push_back(as_mistake({"E-SHAPE",
                                        std::format("\"{}\" has holes, with {} open edges, so the fluid "
                                                    "would run into it",
                                                    skin.name, holes),
                                        "Repair the shape, or allow holes for this run"},
                                       "parts"));
        }
        if (auto room = check_room(flow.value(), folder)) found.push_back(as_mistake(*room, "space.cells"));
        for (auto& problem : check_words(study)) found.push_back(as_mistake(std::move(problem), "steps"));
        return found;
    }

    [[nodiscard]] Outcome<std::vector<std::string>> write_input(const SolverStep& step,
                                                                const fs::path& folder) const override {
        const auto flow = flow_case_of(step.study);
        return flow ? write_case_folder(flow.value(), folder) : flow.problem();
    }

    [[nodiscard]] Outcome<double> start(const SolverStep& step, const fs::path& folder,
                                        const Limits& limits) const override {
        const auto begin = Clock::now();
        const auto task = task_for(folder, limits);
        if (!task) return task.problem();
        if (auto done = make_cells(task.value(), !step.study.setup->parts.empty()); !done) return done;
        const auto mesh = read_case_mesh(task.value().case_folder);
        if (!mesh) return mesh.problem();
        for (const auto& patch : mesh.value().patches) {
            const auto flow_patch = patch.count > 0 || step.study.setup->space->inside;
            if (flow_patch) continue;
            return Problem{"E-MESH", std::format("No cell touches \"{}\"", patch.word),
                           "Use smaller cells, or make them finer at the parts"};
        }
        return solve(step, task.value(), begin);
    }

    [[nodiscard]] Outcome<double> go_on(const SolverStep& step, const fs::path& folder,
                                        const Limits& limits) const override {
        const auto begin = Clock::now();
        const auto task = task_for(folder, limits);
        if (!task) return task.problem();
        remove_cut_times(task.value().case_folder);
        if (!fs::exists(task.value().case_folder / "constant" / "polyMesh" / "faces")) {
            return Problem{"E-RESULT", "The run was stopped before its cells were ready",
                           "Run the study again"};
        }
        return solve(step, task.value(), begin);
    }

    [[nodiscard]] adapters::SolverProgress progress(std::string_view messages) const override {
        const auto printed = read_messages(messages);
        adapters::SolverProgress progress;
        if (printed.goal) goal_ = *printed.goal;
        if (printed.rows.empty()) return progress;
        const auto& last = printed.rows.back();
        if (goal_ > 0.0) progress.share = std::min(1.0, last.time / goal_);
        progress.values.emplace_back("time", last.time);
        progress.values.insert(progress.values.end(), last.values.begin(), last.values.end());
        return progress;
    }

    [[nodiscard]] Outcome<adapters::SolverResults> read_results(const SolverStep& step,
                                                                const fs::path& folder) const override {
        const auto flow = flow_case_of(step.study);
        return flow ? read_flow(flow.value(), folder) : flow.problem();
    }

    [[nodiscard]] adapters::SolverResults saved_moments(const SolverStep& step,
                                                        const fs::path& folder) const override {
        auto results = read_results(step, folder);
        return results ? std::move(results.value()) : adapters::SolverResults{};
    }

  private:
    mutable std::atomic<double> goal_ = 0.0;  ///< of the run it reads now. Messages come in pieces

    static validation::Mistake as_mistake(Problem problem, const std::string& field) {
        validation::Mistake mistake;
        static_cast<Problem&>(mistake) = std::move(problem);
        mistake.field = field;
        return mistake;
    }

    [[nodiscard]] Outcome<Task> task_for(const fs::path& folder, const Limits& limits) const {
        const auto first = program();
        if (!first) return first.problem();
        return Task{first.value().parent_path(), fs::absolute(folder) / kCaseFolder,
                    fs::absolute(folder) / kMessages, limits};
    }

    /// Goes through the stages that are not done yet.
    [[nodiscard]] static Outcome<double> solve(const SolverStep& step, Task task, Clock::time_point begin) {
        const auto read = flow_case_of(step.study);
        if (!read) return read.problem();
        const auto& flow = read.value();
        const double allowed = task.limits.time_s;
        const auto spent = [&] { return std::chrono::duration<double>(Clock::now() - begin).count(); };
        for (const auto& stage : flow.stages) {
            const auto done = saved_times(task.case_folder);
            if (!done.empty() && done.back().time >= stage.until * (1 - 1e-9)) continue;
            // The words of the user may be the whole file. Then it stays as it is.
            const auto& own = flow.own.value("system/controlDict", Json());
            if (!own.is_string()) {
                const auto written =
                    files::write_safely(task.case_folder / "system" / "controlDict",
                                        write_file("controlDict", "dictionary", control_of(flow, stage)));
                if (!written) return written.problem();
            }
            std::ofstream(task.messages, std::ios::app)
                << std::format("Goal = {}\n", flow.stages.back().until);
            task.limits.time_s = allowed - spent();
            auto run = task.limits.cores > 1 ? run_shared(task, flow.application())
                                             : run_task(task, flow.application());
            if (!run) return run;
            if (flow.steady) break;
        }
        return spent();
    }

    /// About two kilobytes for each cell while it is solved.
    static std::optional<Problem> check_room(const FlowCase& flow, const fs::path& folder) {
        double skin = 0.0;
        for (const auto& one : flow.skins) {
            for (const auto& [a, b, c] : one.surface.triangles) {
                const auto at = [&](std::int32_t n) {
                    return one.surface.points[static_cast<std::size_t>(n)];
                };
                skin += 0.5 * length(cross(at(b) - at(a), at(c) - at(a)));
            }
        }
        const double cells = estimated_cells(flow.space, flow.box, skin);
        const double memory =
            static_cast<double>(::sysconf(_SC_PHYS_PAGES)) * static_cast<double>(::sysconf(_SC_PAGE_SIZE));
        const auto fix = "Use larger cells, a smaller space, or fewer steps of finer cells at the parts";
        if (2000.0 * cells > 0.8 * memory) {
            return Problem{"E-MEMORY", std::format("About {:.2g} cells do not fit in the memory here", cells),
                           fix};
        }
        std::error_code failed;
        auto place = fs::absolute(folder);
        while (!place.empty() && !fs::exists(place) && place != place.parent_path())
            place = place.parent_path();
        const auto space = fs::space(place, failed);
        double moments = 0.0, before = 0.0;
        for (const auto& stage : flow.stages) {
            moments += (stage.until - before) / stage.every;
            before = stage.until;
        }
        if (!failed && 400.0 * cells * (moments + 1.0) > static_cast<double>(space.available)) {
            return Problem{"E-DISK",
                           std::format("About {:.2g} cells at {:.0f} saved moments do not fit on the disk",
                                       cells, moments),
                           "Save less often, or use larger cells"};
        }
        return std::nullopt;
    }
};

}  // namespace

std::shared_ptr<const adapters::Solver> make_solver() {
    static const auto one = [] {
        for (const auto& kind : std::vector<validation::ConditionKind>{
                 {"flow_rate", "flow_rate", 1, "Volume for each time that passes this side, along the flow"},
                 {"still", "", 1, "A wall that the fluid sticks to"},
                 {"slip", "", 1, "A wall that the fluid slides along without friction"},
                 {"heat_flux", "heat_flux", 1, "Heat that goes into the fluid here, for each area"}}) {
            static_cast<void>(validation::add_condition_kind(kind));
        }
        return std::make_shared<const FlowSolver>();
    }();
    return one;
}

}  // namespace matrix::openfoam
