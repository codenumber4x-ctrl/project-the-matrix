#pragma once

#include <atomic>
#include <filesystem>
#include <optional>
#include <string>

#include "core/errors/outcome.hpp"

/// The jobs that an outside tool can do for a study, each as one small class. Everybody else knows only the
/// jobs, so a tool can be swapped for another one. A tool that does a job needs three things: a class in its
/// own folder, one line in adapters/register.cpp, and its card and feature list, see adapter.hpp.
namespace matrix::adapters {

/// What a run may use, and how it is ended.
struct Limits {
    double time_s = 3600.0;
    int cores = 1;
    const std::atomic<bool>* stop = nullptr;  ///< ends the work when it becomes true
};

/// What all jobs share.
class JobTool {
  public:
    virtual ~JobTool() = default;
    JobTool(const JobTool&) = delete;
    JobTool& operator=(const JobTool&) = delete;

    /// As typed in a study, and in the list of tools. The feature list of the tool is found under it.
    [[nodiscard]] virtual std::string name() const = 0;
    /// As shown to people.
    [[nodiscard]] virtual std::string label() const = 0;
    /// The program that it starts. E-MISSING says how to get it. Empty for a tool that is inside our own
    /// program.
    [[nodiscard]] virtual Outcome<std::filesystem::path> program() const = 0;
    /// The command that installs it, or empty.
    [[nodiscard]] virtual std::string how_to_get() const = 0;

  protected:
    JobTool() = default;
};

/// Says what is wrong if the program of a tool is missing or does not start.
std::optional<Problem> check_program(const JobTool& tool);
/// The exact source that a tool of ours was built from, or empty.
std::string commit_of(const std::filesystem::path& program);
/// The same. "unknown" for a user's own copy.
Outcome<std::string> version_of(const JobTool& tool);

}  // namespace matrix::adapters
