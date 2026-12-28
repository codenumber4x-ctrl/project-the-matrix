// The muscle material against published human data, on the shape of a real gracilis.
// Data and their sources: docs/references/muscle-data.md.
// Shapes: BodyParts3D, (c) The Database Center for Life Science, CC BY 4.0. Read from the anatomy folder,
// never stored here.
#include <format>

#include "core/geometry/mesh/fibres.hpp"
#include "core/geometry/mesh/refine.hpp"
#include "tests/verification/febio_cases.hpp"

namespace {

using namespace matrix;
using namespace matrix::tests;

/// Binder-Markey 2023: peak stress of the human gracilis. Thelen 2003, young adults: width 0.45 of the
/// force-length curve, passive force (exp(5 (stretch - 1) / 0.6) - 1) / (exp(5) - 1) of the peak, and Hill's
/// force and speed curve with a = 0.25 F0 and 10 lengths per second.
constexpr double peak_stress_Pa = 171e3;
const febio::Material human_muscle{.youngs_modulus_Pa = 12e3,
                                   .poisson_ratio = 0.4998,
                                   .density_kg_m3 = 1060.0,
                                   .active_stress_Pa = peak_stress_Pa,
                                   .activation = 1.0,
                                   .force_length_width = 0.45,
                                   .keeps_volume = true,
                                   .passive_stress_Pa = peak_stress_Pa / std::expm1(5.0),
                                   .passive_growth = 5.0 / 0.6,
                                   .viscosity_Pa_s = (1.0 + 1.0 / 0.25) * peak_stress_Pa / 10.0 / 3.0};

/// The part of a solid between two shares of its length, cut along the borders of elements.
geometry::Mesh part_between(const geometry::Mesh& whole, const Point& along, double from, double to) {
    const auto chosen = geometry::select_along(whole.points, along, from, to);
    std::vector<std::int32_t> number(whole.points.size(), -1);
    for (const auto i : chosen) number[static_cast<std::size_t>(i)] = 0;
    geometry::Mesh part;
    for (auto tet : whole.tets) {
        if (std::ranges::any_of(tet, [&](auto i) { return number[static_cast<std::size_t>(i)] < 0; }))
            continue;
        part.tets.push_back(tet);
    }
    std::ranges::fill(number, -1);
    for (auto& tet : part.tets) {
        for (auto& i : tet) {
            auto& n = number[static_cast<std::size_t>(i)];
            if (n < 0) {
                n = static_cast<std::int32_t>(part.points.size());
                part.points.push_back(whole.points[static_cast<std::size_t>(i)]);
            }
            i = n;
        }
    }
    return part;
}

/// The fleshy part of the gracilis between its tendons. Tendon is far stiffer, so its ends keep their shape.
struct Belly {
    febio::Model model;  ///< moves[0] is the low end, which stays, and moves[1] the high end
    Point along{};
    double length_m = 0.0, area_m2 = 0.0;
};

Belly belly_of(const geometry::Mesh& mesh, const Point& along) {
    const auto low = geometry::select_along(mesh.points, along, 0.0, 0.06);
    const auto high = geometry::select_along(mesh.points, along, 0.94, 1.0);
    const auto fibres = geometry::make_fibres(mesh, low, high);
    REQUIRE(fibres);
    Belly belly;
    belly.along = along;
    const auto ten = geometry::add_middle_points(mesh);
    belly.model = {.mesh = ten,
                   .fibres = fibres.value(),
                   .material = human_muscle,
                   .moves = {hold(geometry::select_along(ten.points, along, 0.0, 0.06)),
                             hold(geometry::select_along(ten.points, along, 0.94, 1.0))},
                   .loads = {}};
    double lowest = 1e9, highest = -1e9;
    for (const auto& p : mesh.points) {
        lowest = std::min(lowest, geometry::dot(p, along));
        highest = std::max(highest, geometry::dot(p, along));
    }
    // Muscle that is free to change its length, and its volume divided by that length, which is how the
    // cross-section of a muscle is measured.
    belly.length_m = 0.88 * (highest - lowest);
    double volume = 0.0;
    for (std::size_t n = 0; n < mesh.tets.size(); ++n) {
        double height = 0.0;
        for (const auto i : mesh.tets[n]) {
            height += 0.25 * geometry::dot(mesh.points[static_cast<std::size_t>(i)], along);
        }
        const double share = (height - lowest) / (highest - lowest);
        if (share > 0.06 && share < 0.94) volume += geometry::volume_of(mesh, n);
    }
    belly.area_m2 = volume / belly.length_m;
    return belly;
}

double pull_of(const Belly& belly, const febio::Results& results) {
    double pull = 0.0;
    for (const auto i : belly.model.moves[1].points) {
        pull += geometry::dot(results.reaction_N[static_cast<std::size_t>(i)], belly.along);
    }
    return pull;
}

/// Forces of the resting and of the fully active muscle, held at `stretch` times its best length.
struct Held {
    double resting_N = 0.0, active_N = 0.0;
};

Held held_at(Belly& belly, double stretch) {
    for (auto& distance : belly.model.moves[1].distance_m) {
        distance = ((stretch - 1.0) * belly.length_m) * belly.along;
    }
    auto& model = belly.model;
    model.seconds = 1.6;
    model.steps = 32;
    model.tolerance = 1e-3;
    if (stretch >= 1.0) {
        model.movement_curve = {{0.0, 0.0}, {1.0, 1.0}};
        model.activation_curve = {{1.1, 0.0}, {1.3, 1.0}};
    } else {
        // A resting muscle that is pushed together folds and carries nothing, so it is active first.
        model.movement_curve = {{0.2, 0.0}, {1.2, 1.0}};
        model.activation_curve = {{0.0, 0.0}, {0.2, 1.0}};
    }
    const files::ScratchFolder folder;
    const auto results = febio::solve_over_time(model, folder.path(), std::chrono::seconds(550), 2);
    INFO((results ? "" : results.problem().code + ": " + results.problem().text));
    REQUIRE(results);
    Held held;
    for (const auto& moment : results.value()) {
        if (stretch >= 1.0 && moment.time_s < 1.1 + 1e-6) held.resting_N = pull_of(belly, moment);
    }
    held.active_N = pull_of(belly, results.value().back());
    return held;
}

/// The fleshy part. Below 0.42 of its length the muscle thins out into its tendon, and at the top it ends in
/// the tendon at the hip. In between, its cross-section goes from 260 to 390 mm2.
const geometry::Mesh& coarse_part() {
    static const auto part =
        part_between(coarse_gracilis(), geometry::long_axis(coarse_gracilis().points), 0.42, 0.93);
    return part;
}

}  // namespace

// Peak stress and best length set the material. Measured forces at other lengths, which judge it, are not in
// the public part of the papers. So the curve that is compared is the published one of the fibres, and the
// test shows that a whole muscle of real shape keeps it.
TEST_CASE("part of TST-MUS-104 force at fixed lengths", "[febio][validation][night]") {
    const Point along = geometry::long_axis(coarse_gracilis().points);
    auto belly = belly_of(coarse_part(), along);
    const double published_N = peak_stress_Pa * belly.area_m2;
    std::vector<double> forces;
    std::string report;
    for (int i = 0; i < 7; ++i) {
        const double stretch = 0.7 + 0.1 * i;
        const auto [resting, active] = held_at(belly, stretch);
        forces.push_back(active - resting);
        report += std::format("{:.1f}: active {:.3f} N, resting {:.3f} N, {:.3f} of the published peak\n",
                              stretch, active - resting, resting, forces.back() / published_N);
    }
    const auto highest = std::ranges::max_element(forces);
    const auto at = static_cast<std::size_t>(highest - forces.begin());
    REQUIRE(at > 0);
    REQUIRE(at < 6);
    // The top of the parabola through the highest force and its neighbours.
    const double left = forces[at - 1], right = forces[at + 1];
    const double shift = 0.5 * (right - left) / (2.0 * *highest - left - right);
    const double best = 0.7 + 0.1 * (static_cast<double>(at) + shift);
    const double peak = *highest + 0.25 * shift * (right - left);
    WARN(report << "Peak " << peak / published_N << " of the published one, at " << best
                << " times the best length");
    CHECK(std::abs(peak / published_N - 1.0) < 0.10);
    CHECK(std::abs(best - 1.0) < 0.05);
}

TEST_CASE("TST-MUS-109 the peak force does not depend on the size of the elements",
          "[febio][verification][night]") {
    const Point along = geometry::long_axis(coarse_gracilis().points);
    auto coarse = belly_of(coarse_part(), along),
         fine = belly_of(geometry::halve_elements(coarse_part()), along);
    const double before = held_at(coarse, 1.0).active_N, now = held_at(fine, 1.0).active_N;
    WARN(std::format("{} elements: {:.3f} N. {} elements: {:.3f} N. Changed by {:.2f} %",
                     coarse.model.mesh.tets.size(), before, fine.model.mesh.tets.size(), now,
                     100.0 * (now / before - 1.0)));
    CHECK(std::abs(now / before - 1.0) < 0.02);
}
