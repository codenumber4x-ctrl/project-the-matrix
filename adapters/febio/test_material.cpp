#include <algorithm>
#include <format>

#include "adapters/febio/febio.hpp"
#include "core/geometry/mesh/quality.hpp"

namespace matrix::febio {
namespace {

constexpr int states = 101;  ///< of each curve

/// Adds a problem for each range in which the second number falls.
void add_falls(std::vector<Problem>& problems, const std::vector<std::array<double, 2>>& curve,
               std::string_view name) {
    for (std::size_t i = 1; i < curve.size(); ++i) {
        const std::size_t start = i - 1;
        while (i < curve.size() && curve[i][1] < curve[i - 1][1]) ++i;
        if (i - 1 == start) continue;
        problems.push_back(
            {"E-CHECK",
             std::format("The material is unstable: its force falls from {0} {1:.2f} to {0} {2:.2f}", name,
                         curve[start][0], curve[i - 1][0]),
             "Stay outside this range, or give the material viscosity"});
    }
}

}  // namespace

Outcome<MaterialTest> test_material(const Material& material, const geometry::Mesh& part,
                                    std::array<double, 2> stretches, double largest_shear,
                                    const std::filesystem::path& folder, engine::Seconds limit) {
    if (!(stretches[0] > 0.0 && stretches[0] < stretches[1]) || !(largest_shear > 0.0)) {
        return Problem{"E-INPUT", "The range of the material test is empty",
                       "Give two rising stretches above 0, and a shear above 0"};
    }
    if (part.tets.empty()) return Problem{"E-INPUT", "The mesh is empty", "Make a mesh first"};
    std::size_t best = 0;
    double best_shape = 0.0;
    for (std::size_t n = 0; n < part.tets.size(); ++n) {
        const double shape = geometry::check_quality({part.points, {part.tets[n]}}).worst_shape;
        if (shape > best_shape) best_shape = shape, best = n;
    }

    // One copy of the element for each state, solved at the same time. The fibres lie along x. A stretch s
    // shrinks both sides by the root of s, and a shear moves y by its size times x.
    const auto place = [&](double from, double to, int i) { return from + (to - from) * i / (states - 1.0); };
    Model model{.mesh = {}, .fibres = {}, .material = material, .moves = {{}}, .loads = {}, .steps = 4};
    model.material.viscosity_Pa_s = 0.0;  // the copies move at different speeds
    auto& move = model.moves[0];
    for (int state = 0; state < 2 * states; ++state) {
        const bool pull = state < states;
        const double s = place(stretches[0], stretches[1], state), side = 1.0 / std::sqrt(s);
        const double shear = place(0.0, largest_shear, state - states);
        geometry::Tet tet{};
        for (std::size_t c = 0; c < 4; ++c) {
            // From the first corner, so that no digits are lost far from zero.
            const Point p = part.points[static_cast<std::size_t>(part.tets[best][c])] -
                            part.points[static_cast<std::size_t>(part.tets[best][0])];
            tet[c] = static_cast<std::int32_t>(model.mesh.points.size());
            move.points.push_back(tet[c]);
            move.distance_m.push_back(pull ? Point{(s - 1.0) * p[0], (side - 1.0) * p[1], (side - 1.0) * p[2]}
                                           : Point{0.0, shear * p[0], 0.0});
            model.mesh.points.push_back(p);
        }
        model.mesh.tets.push_back(tet);
        model.fibres.push_back({1.0, 0.0, 0.0});
    }
    const auto results = solve(model, folder, limit);
    if (!results) return results.problem();

    MaterialTest test;
    for (int i = 0; i < states; ++i) {
        const double s = place(stretches[0], stretches[1], i);
        const auto& pulled = results.value().stress_Pa[static_cast<std::size_t>(i)];
        const auto& sheared = results.value().stress_Pa[static_cast<std::size_t>(states + i)];
        // The sides are free of force, so their stress is taken away from the stress along the fibres.
        test.stretch.push_back({s, (pulled[0] - 0.5 * (pulled[1] + pulled[2])) / s});
        test.shear.push_back({place(0.0, largest_shear, i), sheared[3]});
    }
    add_falls(test.unstable, test.stretch, "stretch");
    add_falls(test.unstable, test.shear, "shear");
    return test;
}

}  // namespace matrix::febio
