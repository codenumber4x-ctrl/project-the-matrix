// What the FEBio tests share: real parts, holds and moves, and exact answers.
// Shapes: BodyParts3D, (c) The Database Center for Life Science, CC BY 4.0. Read from the anatomy folder,
// never stored here.
#pragma once

#include <algorithm>
#include <catch2/catch_message.hpp>
#include <catch2/catch_test_macros.hpp>
#include <map>
#include <set>

#include "adapters/febio/febio.hpp"
#include "core/files/scratch.hpp"
#include "core/geometry/mesh/quality.hpp"
#include "core/geometry/mesh/select.hpp"
#include "tests/mesh_of.hpp"

namespace matrix::tests {

using geometry::Point;
using Matrix3 = std::array<std::array<double, 3>, 3>;
using Stress = std::array<double, 6>;  // xx yy zz xy yz xz

constexpr const char* femur = "FJ3365";
constexpr const char* biceps = "FJ1478";
constexpr const char* gracilis = "FJ1421";
constexpr std::chrono::seconds limit{300};

/// Meshes made in this run are kept in memory, because several tests use the same one.
inline const geometry::Mesh& mesh_of(const std::string& part, double size_mm, double max_move_mm) {
    static std::map<std::pair<std::string, double>, geometry::Mesh> made;
    const std::pair key(part, size_mm);
    if (!made.contains(key)) made.emplace(key, tests::mesh_of(tests::body_part(part), size_mm, max_move_mm));
    return made.at(key);
}
inline const geometry::Mesh& coarse_femur() { return mesh_of(femur, 30.0, 3.0); }
inline const geometry::Mesh& coarse_biceps() { return mesh_of(biceps, 15.0, 1.0); }
inline const geometry::Mesh& coarse_gracilis() { return mesh_of(gracilis, 15.0, 1.0); }

/// Fails the test if FEBio does. More threads than one only for large meshes.
inline febio::Results solved(const febio::Model& model, int threads = 1) {
    const files::ScratchFolder folder;
    const auto results = febio::solve(model, folder.path(), limit, threads);
    INFO((results ? "" : results.problem().code + ": " + results.problem().text));
    REQUIRE(results);
    return results.value();
}

inline std::vector<std::int32_t> surface_points(const geometry::Mesh& mesh) {
    std::vector<std::int32_t> points;
    std::set<std::pair<std::int32_t, std::int32_t>> edges;
    for (const auto& triangle : geometry::surface_of(mesh).triangles) {
        points.insert(points.end(), triangle.begin(), triangle.end());
        for (std::size_t i = 0; i < 3; ++i) edges.insert(std::minmax({triangle[i], triangle[(i + 1) % 3]}));
    }
    for (std::size_t n = 0; n < mesh.middles.size(); ++n) {
        for (std::size_t e = 0; e < 6; ++e) {
            const auto [a, b] = geometry::tet_edges[e];
            if (edges.contains(std::minmax({mesh.tets[n][a], mesh.tets[n][b]}))) {
                points.push_back(mesh.middles[n][e]);
            }
        }
    }
    std::ranges::sort(points);
    const auto repeated = std::ranges::unique(points);
    points.erase(repeated.begin(), repeated.end());
    return points;
}

inline std::vector<std::int32_t> all_points(const geometry::Mesh& mesh) {
    std::vector<std::int32_t> points(mesh.points.size());
    for (std::size_t i = 0; i < points.size(); ++i) points[i] = static_cast<std::int32_t>(i);
    return points;
}

inline febio::Move hold(std::vector<std::int32_t> points) {
    std::vector<Point> still(points.size());
    return {std::move(points), std::move(still)};
}

inline Point times(const Matrix3& m, const Point& p) {
    Point q{};
    for (std::size_t i = 0; i < 3; ++i) q[i] = m[i][0] * p[0] + m[i][1] * p[1] + m[i][2] * p[2];
    return q;
}

/// Moves points so that the body takes the uniform deformation F.
inline febio::Move deform(const geometry::Mesh& mesh, std::vector<std::int32_t> points, const Matrix3& F) {
    febio::Move move{std::move(points), {}};
    for (const auto i : move.points) {
        const Point p = mesh.points[static_cast<std::size_t>(i)];
        move.distance_m.push_back(times(F, p) - p);
    }
    return move;
}

inline double determinant(const Matrix3& F) {
    return F[0][0] * (F[1][1] * F[2][2] - F[1][2] * F[2][1]) -
           F[0][1] * (F[1][0] * F[2][2] - F[1][2] * F[2][0]) +
           F[0][2] * (F[1][0] * F[2][1] - F[1][1] * F[2][0]);
}

inline Matrix3 product(const Matrix3& a, const Matrix3& b) {
    Matrix3 c{};
    for (std::size_t i = 0; i < 3; ++i) {
        for (std::size_t j = 0; j < 3; ++j) {
            for (std::size_t k = 0; k < 3; ++k) c[i][j] += a[i][k] * b[k][j];
        }
    }
    return c;
}

/// From the cross products of the columns.
inline Matrix3 inverse(const Matrix3& m) {
    const auto column = [&](std::size_t c) { return Point{m[0][c], m[1][c], m[2][c]}; };
    Matrix3 rows{};
    for (std::size_t j = 0; j < 3; ++j) {
        rows[j] =
            (1.0 / determinant(m)) * geometry::cross(column((j + 1) % 3), column((j + 2) % 3));
    }
    return rows;
}

/// True stress of each material. T is the stress along the fibre, a its direction after the movement:
///   neo-Hookean     (mu (F F^T - I) + lambda ln J I) / J  +  T a a / J
///   keeps_volume    deviator of (mu F F^T / J^(2/3) + T a a) / J  +  K ln J / J I,  stretch without volume
///   T = peak * activation * stretch * exp(-((stretch - 1)^2) / width)
///       + passive * (exp(growth * (stretch - 1)) - 1), the second only in a stretched fibre
/// The first line of T holds the stretch so that the force for each area before stretching follows the
/// force-length curve, as level H2 in docs/components/mechanics.md says.
inline Stress exact_stress(const Matrix3& F, const febio::Material& m, const Point& fibre = {}) {
    const double E = m.youngs_modulus_Pa, v = m.poisson_ratio;
    const double mu = E / (2.0 * (1.0 + v)), lambda = E * v / ((1.0 + v) * (1.0 - 2.0 * v));
    const double J = determinant(F), shrink = m.keeps_volume ? std::cbrt(J) : 1.0;
    Point a = times(F, fibre);
    double along = 0.0;
    if (const double length = geometry::length(a); length > 0.0) {
        a = (1.0 / length) * a;
        const double stretch = length / shrink;
        along = m.active_stress_Pa * m.activation * stretch *
                std::exp(-(stretch - 1.0) * (stretch - 1.0) / m.force_length_width);
        if (stretch > 1.0) along += m.passive_stress_Pa * std::expm1(m.passive_growth * (stretch - 1.0));
    }
    constexpr std::array<std::pair<std::size_t, std::size_t>, 6> places{
        {{0, 0}, {1, 1}, {2, 2}, {0, 1}, {1, 2}, {0, 2}}};
    Stress stress{};
    for (std::size_t n = 0; n < 6; ++n) {
        const auto [i, j] = places[n];
        const double b = F[i][0] * F[j][0] + F[i][1] * F[j][1] + F[i][2] * F[j][2];
        stress[n] = (mu * b / (shrink * shrink) + along * a[i] * a[j]) / J;
    }
    const double third = (stress[0] + stress[1] + stress[2]) / 3.0;
    const double even = m.keeps_volume ? (lambda + 2.0 / 3.0 * mu) * std::log(J) / J - third
                                       : (lambda * std::log(J) - mu) / J;
    for (std::size_t i = 0; i < 3; ++i) stress[i] += even;
    return stress;
}

inline double size_of(const Stress& s) {
    return std::sqrt(s[0] * s[0] + s[1] * s[1] + s[2] * s[2] +
                     2.0 * (s[3] * s[3] + s[4] * s[4] + s[5] * s[5]));
}

/// Largest difference in any element, as a part of the exact stress.
inline double worst_error(const std::vector<Stress>& found, const std::vector<Stress>& exact) {
    REQUIRE(found.size() == exact.size());
    double worst = 0.0;
    for (std::size_t n = 0; n < found.size(); ++n) {
        Stress difference{};
        for (std::size_t i = 0; i < 6; ++i) difference[i] = found[n][i] - exact[n][i];
        worst = std::max(worst, size_of(difference) / size_of(exact[n]));
    }
    return worst;
}

struct Balance {
    Point force{};
    Point moment{};
};

/// Sums over the moved body, which is where forces really balance.
inline void add_forces(Balance& sum, const febio::Model& model, const febio::Results& results,
                       const std::vector<std::int32_t>& points, const std::optional<Point>& load = {}) {
    for (const auto point : points) {
        const auto i = static_cast<std::size_t>(point);
        const Point force = load ? (1.0 / static_cast<double>(points.size())) * *load : results.reaction_N[i];
        sum.force = sum.force + force;
        sum.moment = sum.moment + geometry::cross(model.mesh.points[i] + results.move_m[i], force);
    }
}

inline const febio::Material bone{.youngs_modulus_Pa = 17e9, .poisson_ratio = 0.3, .density_kg_m3 = 1900.0};
inline const febio::Material muscle{.youngs_modulus_Pa = 60e3,
                                    .poisson_ratio = 0.45,
                                    .density_kg_m3 = 1060.0,
                                    .active_stress_Pa = 300e3,
                                    .activation = 1.0};

constexpr Matrix3 stretch{{{1.5, 0.0, 0.0}, {0.0, 0.88, 0.0}, {0.0, 0.0, 0.88}}};
constexpr Matrix3 shear{{{1.0, 0.3, 0.0}, {0.0, 1.0, 0.0}, {0.0, 0.0, 1.0}}};
constexpr Matrix3 mixed{{{1.2, 0.15, -0.1}, {0.05, 0.9, 0.2}, {0.1, -0.05, 1.1}}};

}  // namespace matrix::tests
