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

namespace {

/// Everything that is only in the words of another tool, and kinds that this one does not know.
std::vector<validation::Mistake> does_not_fit(const validation::Setup& setup, const Solver& solver) {
    const auto can = solver.abilities();
    const auto tool = solver.name();
    std::vector<validation::Mistake> list;
    const auto note = [&](std::string text, std::string field) {
        list.push_back(
            {{"E-INPUT", std::move(text), "Choose another solver, or change this part of the study"},
             0,
             std::move(field),
             true});
    };
    const auto knows = [](const std::vector<std::string>& all, const std::string& name) {
        return std::ranges::find(all, name) != all.end();
    };
    const auto check = [&](const std::vector<validation::SetupCondition>& conditions,
                           const std::string& field) {
        for (std::size_t i = 0; i < conditions.size(); ++i) {
            const auto& one = conditions[i];
            const auto place = std::format("{}[{}]", field, i + 1);
            if (one.kind == "feature" && !one.tools.contains(tool)) {
                note(std::format("\"{}\" is a feature of another tool, and {} has no value for it", one.name,
                                 solver.label()),
                     place);
            } else if (one.kind != "feature" && !knows(can.conditions, one.kind)) {
                note(std::format("{} does not know the condition \"{}\"", solver.label(), one.kind), place);
            }
        }
    };
    for (const auto& material : setup.materials) {
        if (!material.tools.empty() && !material.tools.contains(tool) &&
            !material.values.contains("youngs_modulus")) {
            note(std::format("The material \"{}\" is only in the words of another tool", material.name),
                 "materials." + material.name);
        }
    }
    check(setup.conditions, "conditions");
    for (std::size_t i = 0; i < setup.steps.size(); ++i) {
        const auto& step = setup.steps[i];
        if (!knows(can.physics, step.physics)) {
            note(std::format("{} does not know the physics \"{}\"", solver.label(), step.physics),
                 std::format("steps[{}].physics", i + 1));
        }
        check(step.conditions, std::format("steps[{}].conditions", i + 1));
    }
    return list;
}

}  // namespace

std::vector<validation::Mistake> does_not_fit(const validation::Study& study, const Solver& solver) {
    const auto can = solver.abilities();
    std::vector<validation::Mistake> list;
    const auto look_for = [&](const std::vector<std::string>& known, const std::string& wanted,
                              const std::string& kind, const std::string& field) {
        if (std::ranges::find(known, wanted) != known.end()) return;
        auto text = std::format("{} does not know the {} \"{}\"", solver.label(), kind, wanted);
        if (std::ranges::find(list, text, &validation::Mistake::text) != list.end()) return;
        list.push_back(
            {{"E-INPUT", std::move(text), "Choose another solver, or change this part of the study"},
             0,
             field,
             true});
    };
    if (study.setup) return does_not_fit(*study.setup, solver);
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
