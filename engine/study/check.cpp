#include "engine/study/check.hpp"

#include <algorithm>
#include <format>
#include <map>

#include "core/files/scratch.hpp"
#include "core/geometry/import/surface.hpp"
#include "core/geometry/single_file.hpp"
#include "engine/process/process.hpp"

namespace matrix::engine {
namespace {

using validation::Mistake;

std::map<std::string, SolverCheck>& solver_checks() {
    static std::map<std::string, SolverCheck> all;
    return all;
}

/// A program whose libraries are gone ends with 127 before it does anything.
bool starts(const std::filesystem::path& program) {
    const auto scratch = files::ScratchFolder::make();
    if (!scratch) return true;  // not a fault of the tool. The run itself names it
    const auto& folder = scratch.value().path();
    const auto done = run_program({program.string(), "--help"}, folder, folder / "messages.txt", Seconds(20));
    return done && done.value().exit_code < 126;
}

void check_shape(const validation::Study& study, std::vector<Mistake>& problems) {
    const auto unit = units::parse_unit(study.units);
    const auto surface =
        unit ? geometry::read_surface(study.shape, unit.value()) : Outcome<geometry::Surface>(unit.problem());
    if (!surface) {
        problems.push_back({surface.problem(), 0, "part.file", true});
        return;
    }
    const auto report = geometry::find_problems(surface.value());
    const bool refused = report.open_edges > 0 && !study.allow_holes;
    for (const auto& one : geometry::problems_of(report)) {
        problems.push_back(
            {{one.code, "The shape has a fault: " + one.text,
              refused ? "A run stops here. Repair the shape, or write allow_holes: true under mesh"
                      : "The mesher closes small holes only. Compare the mesh with the real part, "
                        "or repair the shape"},
             0,
             "part.file",
             false});
    }
}

}  // namespace

void add_solver_check(const std::string& solver, SolverCheck check) { solver_checks()[solver] = check; }

std::vector<Mistake> check_tools() {
    std::vector<Mistake> problems;
    for (const auto& [tool, program] :
         {std::pair("ftetwild", "FloatTetwild_bin"), std::pair("febio", "febio4")}) {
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

Outcome<std::vector<Mistake>> check_study(const std::filesystem::path& file,
                                          const validation::Surroundings& project) {
    auto reading = validation::read_study(file, project);
    if (!reading) return reading.problem();
    auto problems = std::move(reading.value().problems);
    const auto& study = reading.value().study;
    if (!study.shape.empty() && !study.units.empty()) check_shape(study, problems);
    const auto check = solver_checks().find(study.solver);
    if (check != solver_checks().end() && std::ranges::none_of(problems, &Mistake::stops)) {
        for (auto& found : check->second(study)) problems.push_back(std::move(found));
    }
    for (auto& missing : check_tools()) problems.push_back(std::move(missing));
    return problems;
}

}  // namespace matrix::engine
