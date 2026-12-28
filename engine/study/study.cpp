#include "engine/study/study.hpp"

#include <chrono>
#include <format>

#include "core/files/atomic_write.hpp"
#include "core/files/fingerprint.hpp"
#include "core/files/yaml.hpp"
#include "core/geometry/mesh/fibres.hpp"
#include "core/geometry/mesh/select.hpp"
#include "core/geometry/mesh/store.hpp"
#include "core/results/origin.hpp"
#include "engine/study/keep.hpp"
#include "engine/study/parts.hpp"
#include "engine/study/shape.hpp"
#include "engine/study/summary.hpp"

namespace fs = std::filesystem;

namespace matrix::engine {
namespace {

/// The names of files may hold anything. JSON holds only UTF-8.
std::string text_of(const Json& value) {
    return value.dump(2, ' ', false, Json::error_handler_t::replace) + "\n";
}

using Clock = std::chrono::steady_clock;
using geometry::Point;
using validation::Study;

double seconds_since(Clock::time_point start) {
    return std::chrono::duration<double>(Clock::now() - start).count();
}

/// One run on its way from the study to its results. Each step answers with a problem, or with nothing.
class StudyRun {
  public:
    using Step = std::optional<Problem>;

    StudyRun(Prepared prepared, const Tell& tell, const std::atomic<bool>& stop)
        : prepared_(std::move(prepared)), tell_(tell), stop_(stop) {
        run_.folder = prepared_.folder;
        facts_.makes_own_mesh = prepared_.solver->abilities().makes_own_mesh;
    }

    Outcome<FinishedRun> go() {
        for (const auto step :
             {&StudyRun::keep_inputs, &StudyRun::mesh, &StudyRun::keep_settings, &StudyRun::find_regions,
              &StudyRun::find_fibres, &StudyRun::solve, &StudyRun::keep_results, &StudyRun::summarize}) {
            if (stop_) return Problem{"E-TOOL", "The run was stopped", "Run it again"};
            if (auto problem = (this->*step)()) return *problem;
        }
        tell_("save", 1.0, "Done");
        return std::move(run_);
    }

  private:
    [[nodiscard]] Study& study() { return prepared_.reading.study; }
    [[nodiscard]] std::string shown(const fs::path& path) const {
        return results::without_home(path, prepared_.study_file.parent_path(), prepared_.project);
    }
    [[nodiscard]] Step write(const char* name, const std::string& text) const {
        const auto written = files::write_safely(run_.folder / name, text);
        return written ? std::nullopt : Step(written.problem());
    }

    Step keep_inputs() {
        facts_.inputs[shown(prepared_.study_file)] = files::fingerprint_of(prepared_.text);
        auto files = shapes_of(study());
        const auto meshes = meshes_of(study());
        files.insert(files.end(), meshes.begin(), meshes.end());
        if (const auto& setup = study().setup) {
            files.push_back(setup->model_file);
            for (const auto& region : setup->regions) files.push_back(region.file);
        }
        for (const auto& path : files) {
            if (path.empty()) continue;
            const auto print = files::fingerprint(path);
            if (!print) return print.problem();
            facts_.inputs[shown(path)] = print.value();
        }
        return write("study.yaml", prepared_.text);
    }

    Step mesh() {
        if (facts_.makes_own_mesh) return std::nullopt;
        if (study().setup) return join();
        if (prepared_.go_on) return mesh_again();
        auto made = get_mesh(study(), run_.folder, tell_, stop_);
        if (!made) return made.problem();
        run_.mesh = std::move(made.value().mesh);
        facts_.mesh = std::move(made.value().facts);
        facts_.mesh_warnings = std::move(made.value().warnings);
        if (const auto seconds = made.value().seconds) facts_.seconds["mesh"] = *seconds;
        return std::nullopt;
    }

    /// The finished meshes of all parts as one, with the regions on them.
    Step join() {
        auto joined = load_parts(*study().setup);
        if (!joined) return joined.problem();
        parts_ = std::move(joined.value());
        run_.mesh = parts_->mesh;
        facts_.mesh = {{"points", run_.mesh.points.size()}, {"elements", run_.mesh.tets.size()}};
        for (const auto& warning : parts_->warnings) facts_.mesh_warnings.push_back({warning, 0, "", false});
        for (const auto& [name, place] : parts_->places) facts_.regions[name] = place.points;
        const auto written = geometry::write_msh(run_.folder / "mesh.msh", run_.mesh);
        return written ? std::nullopt : Step(written.problem());
    }

    /// The mesh of the first part of this run.
    Step mesh_again() {
        auto mesh = geometry::read_mesh(run_.folder / "mesh.msh", std::nullopt);
        if (!mesh) return mesh.problem();
        run_.mesh = std::move(mesh.value());
        facts_.mesh = prepared_.go_on->mesh;
        study().size_m = facts_.mesh.value("size_m", study().size_m);
        study().max_change_m = facts_.mesh.value("max_change_m", study().max_change_m);
        return std::nullopt;
    }

    /// Every value that is used, in SI, and which of them the study does not name.
    Step keep_settings() {
        Json settings = as_json(prepared_.reading)["study"];
        settings["shape"] = shown(study().shape);
        settings["mesh_file"] = study().mesh_file.empty() ? Json() : Json(shown(study().mesh_file));
        settings["changed_settings"] = prepared_.solver_settings;
        settings["from_defaults"] = prepared_.reading.defaults;
        settings["from_command"] = prepared_.from_command;
        return write("settings.yaml", yaml::write(settings));
    }

    /// Regions lie along the longest direction of the original shape, so the mesh does not change it.
    Step find_regions() {
        if (facts_.makes_own_mesh || parts_) return std::nullopt;
        const auto shape = read_shape(study());
        if (!shape) return shape.problem();
        facts_.long_axis = geometry::long_axis(shape.value().points);
        for (const auto& [name, shares] : study().regions) {
            auto points = geometry::select_along(run_.mesh.points, facts_.long_axis, shares[0], shares[1]);
            if (points.empty()) {
                return Problem{"E-INPUT", std::format("The region \"{}\" holds no points of the mesh", name),
                               "Make the region longer, or the elements smaller"};
            }
            facts_.regions[name] = std::move(points);
        }
        return std::nullopt;
    }

    Step find_fibres() {
        if (facts_.makes_own_mesh || !study().is_active()) return std::nullopt;
        tell_("fibres", -1.0, "Finding the fibre directions");
        auto fibres = geometry::make_fibres(run_.mesh, facts_.regions.at(study().fibres_start),
                                            facts_.regions.at(study().fibres_end));
        if (!fibres) return fibres.problem();
        run_.fibres = std::move(fibres.value());
        return std::nullopt;
    }

    [[nodiscard]] adapters::SolverStep step() {
        return {study(),
                run_.mesh,
                facts_.regions,
                run_.fibres,
                prepared_.solver_settings,
                parts_ ? &*parts_ : nullptr};
    }

    Step solve() {
        const auto& solver = *prepared_.solver;
        const auto what =
            facts_.makes_own_mesh ? study().part : std::format("{} elements", run_.mesh.tets.size());
        tell_("solve", 0.0, std::format("Solving {} with {}", what, solver.label()));
        // One limit for the mesher and the solver together
        const double left_s = study().time_s - seconds_since(begin_);
        if (left_s <= 0.0) {
            return Problem{
                "E-TOOL",
                std::format("The time of the study, {:g} s, was used up before solving", study().time_s),
                "Allow more time in resources.time, or use larger elements"};
        }
        if (auto problem = write_input()) return problem;
        const adapters::Limits limits{left_s, study().cores, &stop_};
        const auto seconds = prepared_.go_on ? solver.go_on(step(), run_.folder, limits)
                                             : solver.start(step(), run_.folder, limits);
        if (!seconds) return keep_finished(seconds.problem());
        facts_.seconds["solver"] = seconds.value();
        auto results = solver.read_results(step(), run_.folder);
        if (!results) return keep_finished(results.problem());
        results_ = std::move(results.value());
        if (results_.mesh) run_.mesh = *results_.mesh;
        if (parts_) {
            if (auto table = forces_over_time(*study().setup, *parts_, results_))
                results_.tables.push_back(std::move(*table));
        }
        run_.solved = answer_of(results_);
        run_.von_mises_Pa = von_mises(run_.solved.stress_Pa);
        return std::nullopt;
    }

    /// When a run goes on, its files are there, and the solver has to find them as they are.
    Step write_input() {
        if (prepared_.go_on) {
            solver_files_ = prepared_.go_on->solver_files;
            return std::nullopt;
        }
        auto files = prepared_.solver->write_input(step(), run_.folder);
        if (!files) return files.problem();
        solver_files_ = std::move(files.value());
        if (!study().save.is_set() || !prepared_.solver->abilities().can_go_on) return std::nullopt;
        return write_go_on({prepared_.order, solver_files_, facts_.mesh}, run_.folder);
    }

    /// The solver did not reach the end. What it finished is worth keeping, but the first problem counts.
    Problem keep_finished(const Problem& problem) {
        if (study().save.is_set()) {
            const auto finished = prepared_.solver->saved_moments(step(), run_.folder);
            static_cast<void>(keep_moments(finished, run_.mesh, run_.fibres, run_.folder, false));
        }
        return problem;
    }

    Step keep_results() {
        const auto kept = keep_moments(results_, run_.mesh, run_.fibres, run_.folder, true);
        if (!kept) return kept.problem();
        std::vector<std::string> names;
        if (!facts_.makes_own_mesh) names.emplace_back("mesh.msh");
        names.insert(names.end(), solver_files_.begin(), solver_files_.end());
        names.insert(names.end(), kept.value().begin(), kept.value().end());
        for (const auto& name : names) {
            const auto print = files::fingerprint(run_.folder / name);
            if (!print) return print.problem();
            facts_.outputs[name] = print.value();
        }
        return std::nullopt;
    }

    Step summarize() {
        const auto balance =
            run_.solved.move_m.empty() ? results::Balance{}
            : parts_ ? balance_of(*study().setup, *parts_, run_.solved.move_m, run_.solved.reaction_N,
                                  run_.solved.rounding_N)
                     : results::force_balance(study(), facts_.regions, run_.mesh.points, run_.solved.move_m,
                                              run_.solved.reaction_N, run_.solved.rounding_N);
        facts_.seconds["total"] = seconds_since(begin_);
        run_.summary = summary_of(prepared_, run_, facts_, balance, results_);
        if (auto problem = write("summary.json", text_of(run_.summary))) return problem;
        if (balance.passed.value_or(true)) return std::nullopt;
        return Problem{"E-RESULT", "The forces do not balance",
                       std::format("Do not use the result. See {}", (run_.folder / "summary.json").string())};
    }

    Prepared prepared_;
    const Tell& tell_;
    const std::atomic<bool>& stop_;
    Clock::time_point begin_ = Clock::now();
    FinishedRun run_{};
    RunFacts facts_{};
    adapters::SolverResults results_{};
    std::optional<geometry::JoinedParts> parts_{};  ///< of a study with a list of them
    std::vector<std::string> solver_files_{};
};

}  // namespace

Outcome<FinishedRun> run_study(Prepared prepared, const Tell& tell, const std::atomic<bool>& stop) {
    const auto folder = prepared.folder;
    if (prepared.go_on) {  // what the first part of the run left when it failed
        std::error_code ignored;
        fs::remove(folder / "error.json", ignored);
        int part = 1;
        while (fs::exists(folder / std::format("messages-{}.txt", part), ignored)) ++part;
        fs::rename(folder / adapters::Solver::kMessages, folder / std::format("messages-{}.txt", part),
                   ignored);
    }
    auto run = StudyRun(std::move(prepared), tell, stop).go();
    if (!run && !stop) {
        const auto& [code, text, fix] = run.problem();
        const Json error{{"code", code}, {"what", text}, {"next", fix}};
        // On a full disk, the first error says more than this one.
        static_cast<void>(files::write_safely(folder / "error.json", text_of(error)));
    }
    return run;
}

}  // namespace matrix::engine
