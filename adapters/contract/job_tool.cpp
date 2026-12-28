#include "adapters/contract/job_tool.hpp"

#include <format>

#include "core/files/atomic_write.hpp"
#include "core/files/scratch.hpp"
#include "engine/process/process.hpp"

namespace matrix::adapters {
namespace {

/// A program whose libraries are gone ends with 127 before it does anything.
bool starts(const std::filesystem::path& program) {
    const auto scratch = files::ScratchFolder::make();
    if (!scratch) return true;  // not a fault of the tool. The run itself names it
    const auto& folder = scratch.value().path();
    const auto done = engine::run_program({program.string(), "--help"}, folder, folder / "messages.txt",
                                          engine::Seconds(20));
    return done && done.value().exit_code < 126;
}

}  // namespace

std::optional<Problem> check_program(const JobTool& tool) {
    const auto program = tool.program();
    if (program && (program.value().empty() || starts(program.value()))) return std::nullopt;
    return Problem{"E-MISSING", std::format("{} is {}", tool.name(), program ? "broken" : "missing"),
                   tool.how_to_get().empty() ? "Install The Matrix again" : "Run: " + tool.how_to_get()};
}

std::string commit_of(const std::filesystem::path& program) {
    const auto commit = files::read_all(program.parent_path().parent_path() / "commit");
    if (!commit) return "";
    return commit.value().substr(0, commit.value().find_last_not_of(" \r\n") + 1);
}

Outcome<std::string> version_of(const JobTool& tool) {
    const auto program = tool.program();
    if (!program) return program.problem();
    const auto commit = commit_of(program.value());
    return commit.empty() ? "unknown" : commit;
}

}  // namespace matrix::adapters
