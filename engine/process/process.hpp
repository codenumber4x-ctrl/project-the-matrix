#pragma once

#include <atomic>
#include <chrono>
#include <filesystem>
#include <string>
#include <vector>

#include "core/errors/outcome.hpp"

namespace matrix::engine {

using Seconds = std::chrono::duration<double>;  ///< with parts of a second, and never too large to hold

struct ProcessResult {
    int exit_code = 0;
    double seconds = 0.0;
};

/// Runs a program and waits. No shell is used, so names of files cannot become commands. Its
/// messages go to `log`. After `limit`, or when `stop` becomes true, the program and all it started are
/// ended (E-TOOL). With `keep_log`, new messages are added to those already there.
Outcome<ProcessResult> run_program(const std::vector<std::string>& command,
                                   const std::filesystem::path& folder, const std::filesystem::path& log,
                                   Seconds limit, const std::vector<std::string>& extra_environment = {},
                                   const std::atomic<bool>* stop = nullptr, bool keep_log = false);

/// Ends every program that run_program is waiting for now, and all they started. Each call then answers
/// E-TOOL. May be used from another thread.
void end_programs();

/// The environment of this program, with these entries of the form NAME=value in place of its own.
std::vector<std::string> environment_with(std::vector<std::string> ours);
/// As posix_spawn wants a list of words. It points into `words`.
std::vector<char*> as_c_list(std::vector<std::string>& words);

/// Finds an installed tool: in $MATRIX_TOOLS if that is set, else in .tools of the project this was built
/// from. Never in the current folder, because a folder from someone else could hold a harmful program.
Outcome<std::filesystem::path> find_tool(const std::string& tool, const std::string& program);

}  // namespace matrix::engine
