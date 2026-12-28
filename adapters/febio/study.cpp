#include "adapters/febio/study.hpp"

#include "adapters/febio/adapter.hpp"
#include "adapters/febio/febio.hpp"

namespace matrix::febio {
namespace {

namespace fs = std::filesystem;
using adapters::Limits;
using adapters::SolverResults;
using adapters::SolverStep;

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

Model model_of(const SolverStep& step) {
    const auto& study = step.study;
    Model model{.mesh = step.mesh,
                .fibres = step.fibres,
                .material = material_of(study),
                .moves = {},
                .loads = {},
                .steps = study.steps,
                .raw = study.raw,
                .settings = step.settings};
    for (const auto& one : study.conditions) {
        const auto& points = step.regions.at(one.where);
        if (one.kind == "load") {
            model.loads.push_back({points, Point{one.value}});
        } else {
            model.moves.push_back({points, std::vector<Point>(points.size(), Point{one.value})});
        }
    }
    if (study.save.is_set()) model.save_at_s = study.save.times(model.seconds / model.steps, model.seconds);
    return model;
}

template <class Rows>
geometry::Field field_of(const char* name, bool on_points, const Rows& rows) {
    geometry::Field field{name, on_points, rows.empty() ? 1 : rows.front().size(), {}};
    field.values.reserve(rows.size() * field.width);
    for (const auto& row : rows) field.values.insert(field.values.end(), row.begin(), row.end());
    return field;
}

/// In the words of every solver.
SolverResults results_of(std::vector<Results> moments, double rounding) {
    namespace names = adapters::field_names;
    SolverResults results;
    results.rounding_N = rounding;
    for (auto& one : moments) {
        results.moments.push_back({one.time_s,
                                   {field_of(names::kMovement, true, one.move_m),
                                    field_of(names::kReaction, true, one.reaction_N),
                                    field_of(names::kStress, false, one.stress_Pa),
                                    {names::kVolumeRatio, false, 1, std::move(one.volume_ratio)}}});
    }
    return results;
}

class FebioSolver : public adapters::Solver {
  public:
    [[nodiscard]] std::string name() const override { return make_adapter()->card().name; }
    [[nodiscard]] std::string label() const override { return "FEBio"; }
    [[nodiscard]] std::string how_to_get() const override { return make_adapter()->card().get; }
    [[nodiscard]] Outcome<fs::path> program() const override { return make_adapter()->program(); }

    [[nodiscard]] adapters::SolverAbilities abilities() const override {
        return {.physics = {"structure"},
                .models = {"neo-Hookean", "active fiber stress"},
                .conditions = {"hold", "move", "load", "activation"},
                .can_go_on = true};
    }

    [[nodiscard]] std::vector<validation::Mistake> check(const validation::Study& study,
                                                         const fs::path& folder) const override {
        return check_study(study, folder);
    }
    [[nodiscard]] Outcome<std::vector<std::string>> write_input(const SolverStep& step,
                                                                const fs::path& folder) const override {
        if (auto problem = write_model(model_of(step), folder)) return *problem;
        return std::vector<std::string>{kModelFile};
    }
    [[nodiscard]] Outcome<double> start(const SolverStep& step, const fs::path& folder,
                                        const Limits& limits) const override {
        return run_model(model_of(step), folder, limits, false);
    }
    [[nodiscard]] Outcome<double> go_on(const SolverStep& step, const fs::path& folder,
                                        const Limits& limits) const override {
        return run_model(model_of(step), folder, limits, true);
    }
    [[nodiscard]] adapters::SolverProgress progress(std::string_view messages) const override {
        return {.share = share_reached(messages), .values = {}};
    }
    [[nodiscard]] SolverResults saved_moments(const SolverStep& step, const fs::path& folder) const override {
        return results_of(febio::saved_moments(model_of(step), folder), 0.0);
    }
    [[nodiscard]] Outcome<SolverResults> read_results(const SolverStep& step,
                                                      const fs::path& folder) const override {
        const auto model = model_of(step);
        auto moments = read_moments(model, folder);
        if (!moments) return moments.problem();
        return results_of(std::move(moments.value()), rounding_N(model));
    }
};

}  // namespace

std::shared_ptr<const adapters::Solver> make_solver() { return std::make_shared<const FebioSolver>(); }

}  // namespace matrix::febio
