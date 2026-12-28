#pragma once

#include <atomic>
#include <functional>

#include "core/validation/study.hpp"

/// The engine is a process of its own, so that runs go on when the window closes. It is found, or started, by
/// each of these calls that needs it.
namespace matrix::links {

struct StudyOrder {
    std::filesystem::path study = {};   ///< the file
    std::filesystem::path folder = {};  ///< for the run. It must be new or empty
    validation::Surroundings project = {};
    int cores = 0;                    ///< 0: as the study says
    bool allow_holes = false;         ///< false: as the study says
    std::filesystem::path mesh = {};  ///< a finished .msh file. Empty: as the study says
};

struct RunState {
    std::filesystem::path folder;
    std::string study;
    std::string state;  ///< waiting, running, ok, failed, stopped
    Problem error;      ///< why it failed. Else empty

    [[nodiscard]] bool is_over() const { return state != "waiting" && state != "running"; }
};

struct RunProgress {
    std::string step;    ///< wait, mesh, fibres, solve, save
    double share = 0.0;  ///< of the whole run, from 0 to 1
    std::string text;    ///< also messages of the solver, of more than one line
};

/// The same as engine::check_study, but a crash of a file reader stays in the engine.
Outcome<std::vector<validation::Mistake>> check_study(const StudyOrder& order);

/// Checks, then starts, or lets the run wait for others. E-CHECK when the study has mistakes.
Outcome<RunState> start_run(const StudyOrder& order);

/// Goes on from the last moment that a run saved, with the study as it was. E-CHECKPOINT when there is none.
Outcome<RunState> resume_run(const std::filesystem::path& folder);

/// Tells everything so far, then what is new, and answers when the run is over or `leave` becomes true. Also
/// for runs that ended long ago. The run itself goes on.
Outcome<RunState> watch_run(const std::filesystem::path& folder,
                            const std::function<void(const RunProgress&)>& tell,
                            const std::atomic<bool>& leave);

/// Answers when all programs of the run have ended.
Outcome<RunState> stop_run(const std::filesystem::path& folder);

/// Runs of the engine since it was started. None when there is no engine.
Outcome<std::vector<RunState>> list_runs();

/// The state from the folder of the run, without the engine. A run whose engine has crashed is failed, with
/// E-ENGINE.
Outcome<RunState> read_run(const std::filesystem::path& folder);

/// Where the engine listens. In a folder that only this user can open: $MATRIX_ENGINE_FOLDER, or a place of
/// the system. Each copy of the program has its own engine.
Outcome<std::filesystem::path> engine_address();

/// Answers when somebody listens at the address. Starts the engine if needed.
std::optional<Problem> reach_engine(const std::filesystem::path& address);
[[nodiscard]] bool engine_answers(const std::filesystem::path& address);

}  // namespace matrix::links
