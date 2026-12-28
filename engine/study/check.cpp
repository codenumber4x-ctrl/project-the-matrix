#include "engine/study/check.hpp"

#include <algorithm>
#include <array>
#include <format>

#include "core/files/atomic_write.hpp"
#include "core/files/scratch.hpp"
#include "core/geometry/repair/find.hpp"
#include "engine/process/process.hpp"
#include "engine/study/shape.hpp"
#include "engine/study/solver.hpp"

namespace matrix::engine {
namespace {

using validation::Mistake;

struct NeededTool {
    const char* name;
    const char* program;
};
constexpr std::array kNeeded{NeededTool{"ftetwild", "FloatTetwild_bin"}, NeededTool{"febio", "febio4"}};

/// A program whose libraries are gone ends with 127 before it does anything.
bool starts(const std::filesystem::path& program) {
    const auto scratch = files::ScratchFolder::make();
    if (!scratch) return true;  // not a fault of the tool. The run itself names it
    const auto& folder = scratch.value().path();
    const auto done = run_program({program.string(), "--help"}, folder, folder / "messages.txt", Seconds(20));
    return done && done.value().exit_code < 126;
}

void check_shape(const validation::Study& study, std::vector<Mistake>& problems) {
    const auto surface = read_shape(study);
    if (!surface) {
        problems.push_back({surface.problem(), 0, "part.file", true});
        return;
    }
    const auto report = geometry::find_problems(surface.value());
    const bool refused = report.open_edges > 0 && !study.allow_holes;
    for (auto& one : shape_warnings(geometry::problems_of(report))) {
        if (refused) one.fix = "A run stops here. Repair the shape, or write allow_holes: true under mesh";
        problems.push_back(std::move(one));
    }
}

}  // namespace

std::vector<Mistake> check_tools() {
    std::vector<Mistake> problems;
    for (const auto& [tool, program] : kNeeded) {
        const auto path = find_tool(tool, program);
        if (path && starts(path.value())) continue;
        problems.push_back({{"E-MISSING", std::format("{} is {}", tool, path ? "broken" : "missing"),
                             std::format("Run: pixi run -e tools {}", tool)},
                            0,
                            "",
                            true});
    }
    return problems;
}

Outcome<std::string> version_of(const std::string& tool) {
    const auto* needed = std::ranges::find(kNeeded, tool, &NeededTool::name);
    if (needed == kNeeded.end()) return std::string("unknown");
    const auto program = find_tool(tool, needed->program);
    if (!program) return program.problem();
    const auto commit = files::read_all(program.value().parent_path().parent_path() / "commit");
    if (!commit) return std::string("unknown");
    const auto& text = commit.value();
    return text.substr(0, text.find_last_not_of(" \r\n") + 1);
}

Outcome<std::vector<Mistake>> check_all(const std::filesystem::path& file,
                                        const validation::Surroundings& project) {
    auto reading = validation::read_study(file, project);
    if (!reading) return reading.problem();
    auto problems = std::move(reading.value().problems);
    const auto& study = reading.value().study;
    if (!study.shape.empty() && !study.units.empty()) check_shape(study, problems);
    const auto* solver = find_solver(study.solver);
    if (solver != nullptr && std::ranges::none_of(problems, &Mistake::stops)) {
        for (auto& found : solver->check(study, "runs")) problems.push_back(std::move(found));
    }
    for (auto& missing : check_tools()) problems.push_back(std::move(missing));
    return problems;
}

}  // namespace matrix::engine
