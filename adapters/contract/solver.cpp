#include "adapters/contract/solver.hpp"

#include <algorithm>
#include <format>

#include "adapters/contract/known.hpp"
#include "core/validation/schema.hpp"

namespace matrix::adapters {
namespace {

Known<Solver>& solvers() {
    static Known<Solver> all;
    return all;
}

}  // namespace

Outcome<double> Solver::go_on(const SolverStep&, const std::filesystem::path&, const Limits&) const {
    return Problem{"E-CHECKPOINT", std::format("{} cannot go on with a run that was stopped", label()),
                   "Run the study again"};
}

SolverResults Solver::saved_moments(const SolverStep& step, const std::filesystem::path& folder) const {
    auto results = read_results(step, folder);
    return results ? std::move(results.value()) : SolverResults{};
}

void add_solver(std::shared_ptr<const Solver> solver) {
    validation::offer_tool(validation::ToolJob::kSolver, solver->name());
    solvers().push_back(std::move(solver));
}

std::vector<std::shared_ptr<const Solver>> list_solvers() { return solvers(); }

Outcome<std::shared_ptr<const Solver>> find_solver(const std::string& name) {
    return find_known(solvers(), name, "solver");
}

std::vector<validation::Mistake> does_not_fit(const validation::Study& study, const Solver& solver) {
    const auto can = solver.abilities();
    std::vector<validation::Mistake> list;
    const auto look_for = [&](const std::vector<std::string>& known, const std::string& wanted,
                              const std::string& kind, const std::string& field) {
        if (std::ranges::find(known, wanted) != known.end()) return;
        auto text = std::format("{} does not know the {} \"{}\"", solver.label(), kind, wanted);
        if (std::ranges::find(list, text, &validation::Mistake::text) != list.end()) return;
        list.push_back({{"E-INPUT", std::move(text), "Choose another solver, or change this part of the study"},
                        0,
                        field,
                        true});
    };
    for (const auto& one : study.physics) look_for(can.physics, one, "physics", "steps[1].physics");
    for (const auto& one : study.models) look_for(can.models, one, "model", "material.mechanical.model");
    for (const auto& one : study.conditions) {
        look_for(can.conditions, one.kind, "condition", "steps[1].conditions");
    }
    if (study.activation != 0.0) {
        look_for(can.conditions, "activation", "condition", "steps[1].conditions");
    }
    return list;
}

}  // namespace matrix::adapters
