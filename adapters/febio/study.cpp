#include "adapters/febio/study.hpp"

#include <charconv>

#include "adapters/febio/adapter.hpp"
#include "adapters/febio/febio.hpp"
#include "adapters/febio/setup.hpp"
#include "core/files/atomic_write.hpp"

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

/// What run_model needs to know of a study with a list of parts.
Model times_of(const SolverStep& step) {
    Model model;
    model.seconds = step.study.setup->end_s();
    return model;
}

Outcome<std::vector<std::string>> write_parts(const SolverStep& step, const fs::path& folder) {
    if (auto problem = check_room(static_cast<double>(step.mesh.points.size()),
                                  static_cast<double>(step.mesh.tets.size()), folder)) {
        return *problem;
    }
    const auto catalogue = adapters::catalogue_of(*make_adapter());
    if (!catalogue) return catalogue.problem();
    const auto text = write_setup(step, *catalogue.value());
    if (!text) return text.problem();
    const auto written = files::write_safely(folder / kModelFile, text.value());
    if (!written) return written.problem();
    return std::vector<std::string>{kModelFile};
}

/// FEBio puts how far the whole run is into the title of its window, such as (20%).
std::optional<double> share_in_title(std::string_view messages) {
    const auto start = messages.rfind("\x1b]0;(");
    if (start == std::string_view::npos) return std::nullopt;
    double percent = 0.0;
    const auto* from = messages.data() + start + 5;
    const auto [end, error] = std::from_chars(from, messages.data() + messages.size(), percent);
    const bool whole = error == std::errc{} && end != messages.data() + messages.size() && *end == '%';
    return whole ? std::optional(percent / 100.0) : std::nullopt;
}

class FebioSolver : public adapters::Solver {
  public:
    [[nodiscard]] std::string name() const override { return make_adapter()->card().name; }
    [[nodiscard]] std::string label() const override { return "FEBio"; }
    [[nodiscard]] std::string how_to_get() const override { return make_adapter()->card().get; }
    [[nodiscard]] Outcome<fs::path> program() const override { return make_adapter()->program(); }

    [[nodiscard]] adapters::SolverAbilities abilities() const override {
        std::vector<std::string> physics{"structure"};
        if (const auto catalogue = adapters::catalogue_of(*make_adapter())) {  // its modules
            for (const auto& one : catalogue.value()->features) {
                if (one["kind"] == "analysis") physics.push_back(one["name"]);
            }
        }
        return {
            .physics = std::move(physics),
            .models = {"neo-Hookean", "active fiber stress"},
            .conditions = {"hold", "move", "load", "activation", "pressure", "contact", "spring", "gravity"},
            .can_go_on = true};
    }

    [[nodiscard]] std::vector<validation::Mistake> check(const validation::Study& study,
                                                         const fs::path& folder) const override {
        if (!study.setup) return check_study(study, folder);
        const auto catalogue = adapters::catalogue_of(*make_adapter());
        if (!catalogue) return {{catalogue.problem(), 0, "", true}};
        return check_setup(*study.setup, *catalogue.value());
    }
    [[nodiscard]] Outcome<std::vector<std::string>> write_input(const SolverStep& step,
                                                                const fs::path& folder) const override {
        if (step.parts != nullptr) return write_parts(step, folder);
        if (auto problem = write_model(model_of(step), folder)) return *problem;
        return std::vector<std::string>{kModelFile};
    }
    [[nodiscard]] Outcome<double> start(const SolverStep& step, const fs::path& folder,
                                        const Limits& limits) const override {
        return run_model(step.parts != nullptr ? times_of(step) : model_of(step), folder, limits, false);
    }
    [[nodiscard]] Outcome<double> go_on(const SolverStep& step, const fs::path& folder,
                                        const Limits& limits) const override {
        if (step.parts != nullptr) return Solver::go_on(step, folder, limits);
        return run_model(model_of(step), folder, limits, true);
    }
    [[nodiscard]] adapters::SolverProgress progress(std::string_view messages) const override {
        const auto share = share_in_title(messages);
        return {.share = share ? share : share_reached(messages), .values = {}};
    }
    [[nodiscard]] SolverResults saved_moments(const SolverStep& step, const fs::path& folder) const override {
        if (step.parts != nullptr) {
            const auto catalogue = adapters::catalogue_of(*make_adapter());
            auto found = catalogue ? read_setup(step, *catalogue.value(), folder, false)
                                   : Outcome<SolverResults>(catalogue.problem());
            return found ? std::move(found.value()) : SolverResults{};
        }
        return results_of(febio::saved_moments(model_of(step), folder), 0.0);
    }
    [[nodiscard]] Outcome<SolverResults> read_results(const SolverStep& step,
                                                      const fs::path& folder) const override {
        if (step.parts != nullptr) {
            const auto catalogue = adapters::catalogue_of(*make_adapter());
            if (!catalogue) return catalogue.problem();
            return read_setup(step, *catalogue.value(), folder, true);
        }
        const auto model = model_of(step);
        auto moments = read_moments(model, folder);
        if (!moments) return moments.problem();
        return results_of(std::move(moments.value()), rounding_N(model));
    }
};

}  // namespace

std::shared_ptr<const adapters::Solver> make_solver() { return std::make_shared<const FebioSolver>(); }

}  // namespace matrix::febio
