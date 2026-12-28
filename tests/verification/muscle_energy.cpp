// Where the work of a muscle goes while it lifts a load.
#include <cmath>
#include <format>

#include "core/geometry/mesh/fibres.hpp"
#include "tests/verification/febio_cases.hpp"

namespace {

using namespace matrix;
using namespace matrix::tests;

/// The three edges of an element that meet at its first corner, as columns.
Matrix3 edges_of(const geometry::Mesh& mesh, std::size_t n, const std::vector<Point>& moved) {
    Matrix3 edges{};
    const auto at = [&](std::size_t c) {
        const auto i = static_cast<std::size_t>(mesh.tets[n][c]);
        return mesh.points[i] + moved[i];
    };
    for (std::size_t c = 0; c < 3; ++c) {
        const Point edge = at(c + 1) - at(0);
        for (std::size_t i = 0; i < 3; ++i) edges[i][c] = edge[i];
    }
    return edges;
}

/// Stretch along the fibre, without the change of volume.
double stretch_of(const Matrix3& F, const Point& fibre) {
    return geometry::length(times(F, fibre)) / std::cbrt(determinant(F));
}

/// Active force along the fibre for each square metre before stretching.
double active_force(const febio::Material& m, double stretch, double activation) {
    return m.active_stress_Pa * activation *
           std::exp(-(stretch - 1.0) * (stretch - 1.0) / m.force_length_width);
}

/// Energy that each cubic metre gives back when it is let go: change of shape, of volume, and resting fibres.
double stored(const febio::Material& m, const Matrix3& F, const Point& fibre) {
    const double J = determinant(F), stretch = stretch_of(F, fibre);
    const double mu = m.youngs_modulus_Pa / (2.0 * (1.0 + m.poisson_ratio));
    const double bulk = m.youngs_modulus_Pa / (3.0 * (1.0 - 2.0 * m.poisson_ratio));
    double squares = 0.0;
    for (const auto& row : F) {
        for (const double value : row) squares += value * value;
    }
    double energy = 0.5 * mu * (squares / std::cbrt(J * J) - 3.0) + 0.5 * bulk * std::log(J) * std::log(J);
    constexpr int parts = 100;
    for (int i = 0; i < parts && stretch > 1.0; ++i) {
        const double s = 1.0 + (stretch - 1.0) * (i + 0.5) / parts;
        energy += (stretch - 1.0) / parts * m.passive_stress_Pa * std::expm1(m.passive_growth * (s - 1.0)) / s;
    }
    return energy;
}

/// Heat from the viscosity in one step, for each cubic metre: 2 viscosity D : D seconds, where D is how fast
/// the shape changes.
double lost(const febio::Material& m, const Matrix3& before, const Matrix3& now, double seconds) {
    Matrix3 middle{}, change{};
    for (std::size_t i = 0; i < 3; ++i) {
        for (std::size_t j = 0; j < 3; ++j) {
            middle[i][j] = 0.5 * (before[i][j] + now[i][j]);
            change[i][j] = (now[i][j] - before[i][j]) / seconds;
        }
    }
    const auto speed = product(change, inverse(middle));
    const double third = (speed[0][0] + speed[1][1] + speed[2][2]) / 3.0;
    double sum = 0.0;
    for (std::size_t i = 0; i < 3; ++i) {
        for (std::size_t j = 0; j < 3; ++j) {
            const double D = 0.5 * (speed[i][j] + speed[j][i]) - (i == j ? third : 0.0);
            sum += D * D;
        }
    }
    return 2.0 * m.viscosity_Pa_s * sum * seconds;
}

}  // namespace

// Elements with four points, because their deformation is the same everywhere inside, so that each energy is
// found from the movement alone, with no number from FEBio's stress.
TEST_CASE("TST-MUS-110 the work of a biceps that lifts a load is found again", "[febio][verification]") {
    const auto& mesh = coarse_biceps();
    const Point along = geometry::long_axis(mesh.points);
    const auto low = geometry::select_along(mesh.points, along, 0.0, 0.1);
    const auto high = geometry::select_along(mesh.points, along, 0.9, 1.0);
    const auto fibres = geometry::make_fibres(mesh, low, high);
    REQUIRE(fibres);
    febio::Material material = muscle;
    material.keeps_volume = true;
    material.activation = 0.2;
    material.passive_stress_Pa = 2e3;
    material.passive_growth = 8.0;
    material.viscosity_Pa_s = 5e3;
    const Point load = 2.0 * along;
    // The load hangs still from 0.3 s, and the muscle is active from 0.4 s.
    const febio::Model model{.mesh = mesh,
                             .fibres = fibres.value(),
                             .material = material,
                             .moves = {hold(low)},
                             .loads = {{high, load}},
                             .steps = 100,
                             .seconds = 1.0,
                             .tolerance = 1e-4,
                             .activation_curve = {{0.4, 0.0}, {0.7, 1.0}},
                             .movement_curve = {{0.0, 0.0}, {0.3, 1.0}}};
    const files::ScratchFolder folder;
    const auto moments = febio::solve_over_time(model, folder.path(), limit);
    if (!moments) std::filesystem::copy(folder.path(), "/tmp/claude-0/s/029990374933/scratchpad/phys/fail", std::filesystem::copy_options::recursive | std::filesystem::copy_options::overwrite_existing);
    INFO((moments ? "" : moments.problem().text));
    REQUIRE(moments);

    const auto activation = [](double time) { return 0.2 * std::clamp((time - 0.4) / 0.3, 0.0, 1.0); };
    const std::vector<Point> unmoved(mesh.points.size());
    double by_muscle = 0.0, on_load = 0.0, kept = 0.0, heat = 0.0, shortest = 1e9;
    for (std::size_t t = 1; t < moments.value().size(); ++t) {
        const auto &before = moments.value()[t - 1], &now = moments.value()[t];
        if (before.time_s < 0.4 - 1e-9) continue;
        for (const auto point : high) {
            const auto i = static_cast<std::size_t>(point);
            on_load -= geometry::dot(now.move_m[i] - before.move_m[i], load) / static_cast<double>(high.size());
        }
        for (std::size_t n = 0; n < mesh.tets.size(); ++n) {
            const double volume = geometry::volume_of(mesh, n);
            const auto rest = inverse(edges_of(mesh, n, unmoved));
            const auto F0 = product(edges_of(mesh, n, before.move_m), rest);
            const auto F1 = product(edges_of(mesh, n, now.move_m), rest);
            const Point& fibre = model.fibres[n];
            const double s0 = stretch_of(F0, fibre), s1 = stretch_of(F1, fibre);
            by_muscle -= volume * 0.5 * (s1 - s0) *
                         (active_force(material, s0, activation(before.time_s)) +
                          active_force(material, s1, activation(now.time_s)));
            kept += volume * (stored(material, F1, fibre) - stored(material, F0, fibre));
            heat += volume * lost(material, F0, F1, now.time_s - before.time_s);
            shortest = std::min(shortest, s1);
        }
    }
    const double difference = (by_muscle - on_load - kept - heat) / by_muscle;
    WARN(std::format("Muscle {:.5f} J = load {:.5f} J + stored {:.5f} J + lost {:.5f} J, off by {:.2e}. "
                     "Shortest fibre {:.2f}",
                     by_muscle, on_load, kept, heat, difference, shortest));
    // Each part must matter, or its error would not be seen.
    CHECK(on_load > 0.1 * by_muscle);
    CHECK(std::abs(kept) > 0.02 * by_muscle);
    CHECK(heat > 0.02 * by_muscle);
    CHECK(std::abs(difference) < 0.01);
}
