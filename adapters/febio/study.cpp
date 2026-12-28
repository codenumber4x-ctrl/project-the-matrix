#include "adapters/febio/study.hpp"

#include "adapters/contract/tools.hpp"
#include "adapters/febio/febio.hpp"

namespace matrix::febio {
namespace {

using engine::SolverAnswer;
using engine::SolverInput;

Material material_of(const validation::Study& study) {
    const auto& values = study.values;
    Material material;
    material.youngs_modulus_Pa = values.at("youngs_modulus").si;
    material.poisson_ratio = values.at("poisson_ratio").si;
    material.density_kg_m3 = values.at("density").si;
    if (study.is_active()) {
        material.active_stress_Pa = values.at("active_stress").si;
        material.force_length_width = values.at("force_length_width").si;
        material.activation = study.activation;
    }
    return material;
}

Model model_of(const SolverInput& input) {
    const auto& study = input.study;
    Model model{.mesh = input.mesh,
                .fibres = input.fibres,
                .material = material_of(study),
                .moves = {},
                .loads = {},
                .steps = study.steps,
                .raw = study.raw,
                .settings = input.settings};
    for (const auto& one : study.conditions) {
        const auto& points = input.regions.at(one.where);
        if (one.kind == "load") {
            model.loads.push_back({points, Point{one.value}});
        } else {
            model.moves.push_back({points, std::vector<Point>(points.size(), Point{one.value})});
        }
    }
    return model;
}

Outcome<SolverAnswer> solve_study(const SolverInput& input, const std::filesystem::path& folder,
                                  engine::Seconds limit) {
    auto solved = solve(model_of(input), folder, limit, input.study.cores);
    if (!solved) return solved.problem();
    auto& found = solved.value();
    return SolverAnswer{std::move(found.move_m),    std::move(found.reaction_N),
                        std::move(found.stress_Pa), std::move(found.volume_ratio),
                        found.rounding_N,           found.seconds};
}

Outcome<Json> settings_of(const std::filesystem::path& project) {
    const auto all = adapters::read_tool_settings(project);
    if (!all) return all.problem();
    return all.value().value("febio", Json::object());
}

}  // namespace

engine::Solver study_solver() {
    return {.check = check_study, .settings = settings_of, .solve = solve_study};
}

}  // namespace matrix::febio
