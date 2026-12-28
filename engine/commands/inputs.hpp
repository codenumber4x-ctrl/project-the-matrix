#pragma once

#include "core/commands/session.hpp"
#include "core/validation/study.hpp"

/// What the commands of studies and those of runs share.
namespace matrix::engine {

inline constexpr const char* kGroup = "Studies and runs";

struct ChosenStudy {
    std::filesystem::path file;
    validation::Surroundings project;
    std::string item;  ///< ID, or empty for a file that belongs to no project
};

/// An item of the open project, or a file. Without a project, only a file.
Outcome<ChosenStudy> choose_study(const Session& session, const std::string& wanted);

/// Empty when it is left out.
std::string text_in(const Json& inputs, const char* name);
bool flag_in(const Json& inputs, const char* name, bool standard);

/// The description of an input that may be left out.
InputInfo optional(std::string name, std::string kind, std::string help, Json standard = nullptr);

/// RunStudy, StopRun, WatchRun, and ListRuns.
void add_run_commands();

}  // namespace matrix::engine
