// The kinds of elements that we offer, against exact answers that hold for any shape.
#include <catch2/generators/catch_generators.hpp>
#include <format>
#include <functional>

#include "core/geometry/mesh/refine.hpp"
#include "tests/verification/febio_cases.hpp"

namespace {

using namespace matrix;
using namespace matrix::tests;

/// A small movement of any body that needs no force inside it, and its stress.
struct Exact {
    std::function<Point(const Point&)> move;
    std::function<Stress(const Point&)> stress;
};

/// Pure bending around y of a body that lies along z, by `curve` radians for each metre. No other stress than
/// E curve x along z (Timoshenko and Goodier, Theory of Elasticity, 3rd edition, article 102).
Exact bending(const febio::Material& m, const Point& centre, double curve) {
    const double v = m.poisson_ratio, E = m.youngs_modulus_Pa;
    return {[=](const Point& p) {
                const auto [x, y, z] = std::array<double, 3>(p - centre);
                return curve * Point{-0.5 * (z * z + v * (x * x - y * y)), -v * x * y, x * z};
            },
            [=](const Point& p) { return Stress{0.0, 0.0, E * curve * (p - centre)[0], 0.0, 0.0, 0.0}; }};
}

/// Waves of length 2 pi / k along z, which grow with the distance from the centre. The movement is the slope
/// of h = size cos(kz) cosh(kx). As the second slopes of h add up to 0, the volume does not change and the
/// forces balance for every stiffness.
Exact waves(const febio::Material& m, const Point& centre, double k, double size) {
    const double mu = m.youngs_modulus_Pa / (2.0 * (1.0 + m.poisson_ratio));
    return {[=](const Point& p) {
                const auto [x, y, z] = std::array<double, 3>(p - centre);
                return size * k *
                       Point{std::cos(k * z) * std::sinh(k * x), 0.0, -std::sin(k * z) * std::cosh(k * x)};
            },
            [=](const Point& p) {
                const auto [x, y, z] = std::array<double, 3>(p - centre);
                const double pull = 2.0 * mu * size * k * k * std::cos(k * z) * std::cosh(k * x);
                return Stress{pull, 0.0, -pull,
                              0.0,  0.0, -2.0 * mu * size * k * k * std::sin(k * z) * std::sinh(k * x)};
            }};
}

Point middle_of(const geometry::Mesh& mesh) {
    Point sum{};
    double volume = 0.0;
    for (std::size_t n = 0; n < mesh.tets.size(); ++n) {
        const double part = geometry::volume_of(mesh, n);
        for (const auto i : mesh.tets[n])
            sum = sum + (0.25 * part) * mesh.points[static_cast<std::size_t>(i)];
        volume += part;
    }
    return (1.0 / volume) * sum;
}

febio::Model given_on_the_surface(const geometry::Mesh& mesh, const febio::Material& material,
                                  const Exact& exact) {
    febio::Move move{surface_points(mesh), {}};
    for (const auto i : move.points)
        move.distance_m.push_back(exact.move(mesh.points[static_cast<std::size_t>(i)]));
    return {.mesh = mesh, .fibres = {}, .material = material, .moves = {move}, .loads = {}, .steps = 1};
}

/// Largest differences inside the body, as parts of the largest movement and stress.
struct Errors {
    double move = 0.0, stress = 0.0;
};

Errors errors_of(const geometry::Mesh& mesh, const febio::Results& results, const Exact& exact) {
    double move = 0.0, stress = 0.0, largest_move = 0.0, largest_stress = 0.0;
    for (std::size_t i = 0; i < mesh.points.size(); ++i) {
        const Point right = exact.move(mesh.points[i]);
        move = std::max(move, geometry::length(results.move_m[i] - right));
        largest_move = std::max(largest_move, geometry::length(right));
    }
    for (std::size_t n = 0; n < mesh.tets.size(); ++n) {
        Point centre{};
        for (const auto i : mesh.tets[n]) centre = centre + 0.25 * mesh.points[static_cast<std::size_t>(i)];
        const Stress right = exact.stress(centre);
        Stress difference = results.stress_Pa[n];
        for (std::size_t i = 0; i < 6; ++i) difference[i] -= right[i];
        stress = std::max(stress, size_of(difference));
        largest_stress = std::max(largest_stress, size_of(right));
    }
    return {move / largest_move, stress / largest_stress};
}

/// Root of the summed square of the difference in movement over the whole body, also between the points.
double error_over_volume(const geometry::Mesh& mesh, const febio::Results& results, const Exact& exact) {
    // Four Gauss points along each side of a cube, which is then folded into the element.
    constexpr std::array<std::array<double, 2>, 4> gauss{{{0.0694318442029737, 0.1739274225687269},
                                                          {0.3300094782075719, 0.3260725774312731},
                                                          {0.6699905217924281, 0.3260725774312731},
                                                          {0.9305681557970263, 0.1739274225687269}}};
    double sum = 0.0;
    for (std::size_t n = 0; n < mesh.tets.size(); ++n) {
        const double volume = geometry::volume_of(mesh, n);
        for (const auto& [a, wa] : gauss) {
            for (const auto& [b, wb] : gauss) {
                for (const auto& [c, wc] : gauss) {
                    const std::array<double, 4> share{(1.0 - a) * (1.0 - b) * (1.0 - c), a, b * (1.0 - a),
                                                      c * (1.0 - a) * (1.0 - b)};
                    Point place{}, move{};
                    for (std::size_t i = 0; i < 4; ++i) {
                        const auto corner = static_cast<std::size_t>(mesh.tets[n][i]);
                        const double weight =
                            mesh.middles.empty() ? share[i] : share[i] * (2.0 * share[i] - 1.0);
                        place = place + share[i] * mesh.points[corner];
                        move = move + weight * results.move_m[corner];
                    }
                    for (std::size_t e = 0; !mesh.middles.empty() && e < 6; ++e) {
                        const auto [i, j] = geometry::tet_edges[e];
                        move = move + (4.0 * share[i] * share[j]) *
                                          results.move_m[static_cast<std::size_t>(mesh.middles[n][e])];
                    }
                    const Point difference = move - exact.move(place);
                    sum += 6.0 * volume * wa * wb * wc * (1.0 - a) * (1.0 - a) * (1.0 - b) *
                           geometry::dot(difference, difference);
                }
            }
        }
    }
    return std::sqrt(sum);
}

febio::Material soft(double poisson_ratio) {
    return {.youngs_modulus_Pa = 60e3, .poisson_ratio = poisson_ratio, .keeps_volume = true};
}

/// So small that the answer for small movements holds: the largest slope is about 2e-7.
constexpr double curve = 1e-6;

}  // namespace

TEST_CASE("TST-MECH-101 stretch and shear give the same stress in every element", "[febio][verification]") {
    const bool curved = GENERATE(false, true);
    const bool keeps_volume = GENERATE(false, true);
    const auto [name, F] = GENERATE(table<std::string, Matrix3>(
        {{"stretch to 1.5", stretch}, {"shear 0.3", shear}, {"stretch, shear, and turn", mixed}}));
    const auto mesh = curved ? geometry::add_middle_points(coarse_femur()) : coarse_femur();
    const auto material = keeps_volume ? soft(0.45) : bone;
    const auto results = solved({.mesh = mesh,
                                 .fibres = {},
                                 .material = material,
                                 .moves = {deform(mesh, surface_points(mesh), F)},
                                 .loads = {}});
    const double error =
        worst_error(results.stress_Pa, std::vector(mesh.tets.size(), exact_stress(F, material)));
    const auto [low, high] = std::ranges::minmax(results.volume_ratio);
    INFO(std::format("{}, {} points in each element: worst relative error {:.2e} in {} elements", name,
                     curved ? 10 : 4, error, mesh.tets.size()));
    CHECK(error < 1e-6);
    CHECK(std::abs(low - determinant(F)) < 1e-6);
    CHECK(std::abs(high - determinant(F)) < 1e-6);
}

TEST_CASE("TST-MECH-102 bending a femur", "[febio][verification]") {
    std::string report;
    Errors last;
    for (auto mesh = coarse_femur(); mesh.tets.size() < 40'000; mesh = geometry::halve_elements(mesh)) {
        const auto ten = geometry::add_middle_points(mesh);
        const auto exact = bending(bone, middle_of(mesh), curve);
        const auto four_point = errors_of(mesh, solved(given_on_the_surface(mesh, bone, exact)), exact);
        last = errors_of(ten, solved(given_on_the_surface(ten, bone, exact)), exact);
        report += std::format(
            "{} elements: movement off by {:.2e} and stress by {:.2e}. With four points {:.2e} and {:.2e}\n",
            mesh.tets.size(), last.move, last.stress, four_point.move, four_point.stress);
    }
    INFO(report);
    CHECK(last.move < 0.01);
    CHECK(last.stress < 0.01);
}

TEST_CASE("TST-MECH-103 bending a femur that hardly changes volume", "[febio][verification]") {
    std::string report;
    auto mesh = coarse_femur();
    const auto material = soft(0.4995);
    for (int i = 0; i < 3; ++i, mesh = geometry::halve_elements(mesh)) {
        const auto ten = geometry::add_middle_points(mesh);
        const auto exact = bending(material, middle_of(mesh), curve);
        const auto four_point = errors_of(mesh, solved(given_on_the_surface(mesh, material, exact)), exact);
        const auto found = errors_of(ten, solved(given_on_the_surface(ten, material, exact)), exact);
        report += std::format(
            "{} elements: movement off by {:.2e} and stress by {:.2e}. With four points {:.2e} and {:.2e}\n",
            mesh.tets.size(), found.move, found.stress, four_point.move, four_point.stress);
        INFO(report);
        CHECK(found.move < 0.02);
        CHECK(found.stress < 0.02);
    }
}

TEST_CASE("TST-MESH-103 finer elements reduce the error as theory says", "[febio][verification][night]") {
    const bool curved = GENERATE(false, true);
    auto mesh = coarse_femur();
    if (!curved) mesh = geometry::halve_elements(mesh);
    const auto exact = waves(bone, middle_of(mesh), 10.0, 1e-8);
    std::vector<double> errors;
    std::string report;
    for (int i = 0; i < 3; ++i, mesh = geometry::halve_elements(mesh)) {
        const auto used = curved ? geometry::add_middle_points(mesh) : mesh;
        errors.push_back(error_over_volume(used, solved(given_on_the_surface(used, bone, exact), 2), exact));
        report += std::format("{} elements: {:.3e}", mesh.tets.size(), errors.back());
        if (i > 0)
            report += std::format(", order {:.3f}", std::log2(errors[errors.size() - 2] / errors.back()));
        report += "\n";
    }
    INFO((curved ? "ten points\n" : "four points\n") << report);
    CHECK(std::abs(std::log2(errors[1] / errors[2]) - (curved ? 3.0 : 2.0)) < 0.1);
}
