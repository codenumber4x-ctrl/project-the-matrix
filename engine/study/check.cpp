#include "engine/study/check.hpp"

#include <algorithm>

#include "adapters/contract/mesher.hpp"
#include "adapters/contract/solver.hpp"
#include "core/geometry/repair/find.hpp"
#include "engine/study/shape.hpp"

namespace matrix::engine {
namespace {

using validation::Mistake;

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

std::vector<Mistake> check_tools(const validation::Study& study) {
    std::vector<Mistake> problems;
    const auto check = [&](const auto& tool) {
        const auto missing = tool ? adapters::check_program(*tool.value()) : tool.problem();
        if (missing) problems.push_back({*missing, 0, "", true});
    };
    if (!study.setup) check(adapters::find_mesher(study.mesher));
    check(adapters::find_solver(study.solver));
    return problems;
}

std::vector<Mistake> check_solver(const validation::Study& study, const std::filesystem::path& folder) {
    const auto solver = adapters::find_solver(study.solver);
    if (!solver) return {{solver.problem(), 0, "steps[1].solver", true}};
    auto found = adapters::does_not_fit(study, *solver.value());
    return found.empty() ? solver.value()->check(study, folder) : found;
}

Outcome<std::vector<Mistake>> check_all(const std::filesystem::path& file,
                                        const validation::Surroundings& project) {
    auto reading = validation::read_study(file, project);
    if (!reading) return reading.problem();
    auto problems = std::move(reading.value().problems);
    const auto& study = reading.value().study;
    if (!study.shape.empty() && !study.units.empty()) check_shape(study, problems);
    if (std::ranges::none_of(problems, &Mistake::stops)) {
        for (auto& found : check_solver(study, "runs")) problems.push_back(std::move(found));
    }
    for (auto& missing : check_tools(study)) problems.push_back(std::move(missing));
    return problems;
}

}  // namespace matrix::engine
