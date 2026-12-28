#pragma once

#include <algorithm>
#include <cmath>
#include <format>

#include "adapters/febio/febio.hpp"
#include "core/commands/command.hpp"
#include "core/files/atomic_write.hpp"
#include "core/geometry/mesh/select.hpp"
#include "core/geometry/mesh/store.hpp"
#include "tests/mesh_of.hpp"

namespace matrix::tests {

/// A coarse femur, meshed once for each test program, because each new mesh is a little different.
inline const geometry::Mesh& small_femur() {
    static const auto mesh = mesh_of(body_part("FJ3365"), 25.0, 3.0);
    return mesh;
}

/// The femur stands on its low end, and its high end carries `load_N`.
inline febio::Model standing_femur(double load_N) {
    febio::Model model;
    model.mesh = small_femur();
    model.material = {.youngs_modulus_Pa = 19.9e9, .poisson_ratio = 0.3, .density_kg_m3 = 1900.0};
    const geometry::Point up = geometry::long_axis(model.mesh.points);
    model.moves.push_back({geometry::select_along(model.mesh.points, up, 0.0, 0.1), {}});
    model.moves[0].distance_m.resize(model.moves[0].points.size());
    if (load_N != 0.0) {
        model.loads.push_back({geometry::select_along(model.mesh.points, up, 0.9, 1.0), {0.0, 0.0, -load_N}});
    }
    model.steps = 1;
    return model;
}

/// A finished run in `folder`, as a study leaves it: the solver's own files, result.vtu, and the settings.
inline void small_run(const std::filesystem::path& folder, double load_N) {
    std::filesystem::create_directories(folder);
    const auto model = standing_femur(load_N);
    const auto solved = febio::solve(model, folder, engine::Seconds(300));
    if (!solved) FAIL(solved.problem().text);
    std::vector<double> movement, reaction, stress, mises;
    for (const auto& p : solved.value().move_m) movement.insert(movement.end(), p.begin(), p.end());
    for (const auto& p : solved.value().reaction_N) reaction.insert(reaction.end(), p.begin(), p.end());
    for (const auto& s : solved.value().stress_Pa) {
        stress.insert(stress.end(), s.begin(), s.end());
        mises.push_back(
            std::sqrt(0.5 * (std::pow(s[0] - s[1], 2) + std::pow(s[1] - s[2], 2) + std::pow(s[2] - s[0], 2)) +
                      3.0 * (s[3] * s[3] + s[4] * s[4] + s[5] * s[5])));
    }
    REQUIRE(geometry::write_vtu(folder / "result.vtu", model.mesh,
                                {{"movement (m)", true, 3, movement},
                                 {"reaction (N)", true, 3, reaction},
                                 {"stress (Pa)", false, 6, stress},
                                 {"von Mises stress (Pa)", false, 1, mises},
                                 {"volume ratio", false, 1, solved.value().volume_ratio}})
                .ok());
    const auto load = std::format("steps:\n  - id: press\n    load: {} N\nthreads: 1\n", load_N);
    REQUIRE(files::write_safely(folder / "settings.yaml", load).ok());
    const Json summary{{"versions", {{"febio", "4.13"}}},
                       {"results", {{"largest_von_mises_Pa", *std::ranges::max_element(mises)}}},
                       {"balance", {{"force_left_over", 1e-9}, {"limit", 1e-6}, {"passed", true}}},
                       {"warnings", Json::array()}};
    REQUIRE(files::write_safely(folder / "summary.json", summary.dump()).ok());
}

}  // namespace matrix::tests
