#include "core/geometry/mesh/fibres.hpp"

#include <Eigen/IterativeLinearSolvers>
#include <Eigen/SparseCore>
#include <algorithm>
#include <format>

#include "core/geometry/mesh/quality.hpp"

namespace matrix::geometry {
namespace {

using Gradients = std::array<Point, 4>;

/// How the value inside an element changes with the value at each corner.
Gradients corner_gradients(const Mesh& mesh, std::size_t tet) {
    std::array<Point, 4> p;
    for (std::size_t c = 0; c < 4; ++c) p[c] = mesh.points[static_cast<std::size_t>(mesh.tets[tet][c])];
    const double six_volumes = 6.0 * volume_of(mesh, tet);
    Gradients g;
    g[1] = (1.0 / six_volumes) * cross(p[2] - p[0], p[3] - p[0]);
    g[2] = (1.0 / six_volumes) * cross(p[3] - p[0], p[1] - p[0]);
    g[3] = (1.0 / six_volumes) * cross(p[1] - p[0], p[2] - p[0]);
    g[0] = -1.0 * (g[1] + g[2] + g[3]);
    return g;
}

/// Inside an end the value does not change, so an element there continues the direction of its
/// neighbours, layer by layer. Returns how many elements have no such neighbour.
std::size_t fill_from_neighbours(const Mesh& mesh, std::vector<Point>& directions, std::vector<bool>& known) {
    auto missing = static_cast<std::size_t>(std::ranges::count(known, false));
    while (missing > 0) {
        std::vector<Point> sum(mesh.points.size());
        for (std::size_t n = 0; n < mesh.tets.size(); ++n) {
            if (!known[n]) continue;
            for (const auto corner : mesh.tets[n]) {
                auto& s = sum[static_cast<std::size_t>(corner)];
                s = s + directions[n];
            }
        }
        std::vector<std::size_t> found;
        for (std::size_t n = 0; n < mesh.tets.size(); ++n) {
            if (known[n]) continue;
            Point mean{};
            for (const auto corner : mesh.tets[n]) mean = mean + sum[static_cast<std::size_t>(corner)];
            if (length(mean) < 1e-9) continue;
            directions[n] = (1.0 / length(mean)) * mean;
            found.push_back(n);
        }
        if (found.empty()) return missing;
        for (const auto n : found) known[n] = true;
        missing -= found.size();
    }
    return 0;
}

}  // namespace

Outcome<std::vector<Point>> make_fibres(const Mesh& mesh, const std::vector<std::int32_t>& start,
                                        const std::vector<std::int32_t>& end) {
    if (mesh.tets.empty()) return Problem{"E-INPUT", "The mesh has no elements", "Make a mesh first"};
    if (const auto bad = check_quality(mesh).inverted; !bad.empty()) {
        return Problem{"E-MESH", std::format("Element {} is flat or inside out", bad[0] + 1), "Mesh again"};
    }

    // 0 and 1 are held. Every other point used by an element gets a row in the equations.
    constexpr int kUnused = -1, kHeld = -2;
    std::vector<int> row(mesh.points.size(), kUnused);
    std::vector<double> value(mesh.points.size(), 0.0);
    for (const bool at_end : {false, true}) {
        const auto& side = at_end ? end : start;
        if (side.empty())
            return Problem{"E-INPUT", "An end of the muscle has no points", "Choose a wider end"};
        for (const auto i : side) {
            if (i < 0 || static_cast<std::size_t>(i) >= mesh.points.size()) {
                return Problem{"E-INPUT", std::format("The mesh has no point {}", i),
                               "Choose the ends on this mesh"};
            }
            const auto at = static_cast<std::size_t>(i);
            if (at_end && row[at] == kHeld && value[at] == 0.0) {
                return Problem{"E-INPUT", std::format("Point {} belongs to both ends", i),
                               "Choose narrower ends"};
            }
            row[at] = kHeld;
            value[at] = at_end ? 1.0 : 0.0;
        }
    }
    int rows = 0;
    for (const auto& t : mesh.tets) {
        for (const auto corner : t) {
            if (auto& r = row[static_cast<std::size_t>(corner)]; r == kUnused) r = rows++;
        }
    }

    std::vector<Eigen::Triplet<double>> entries;
    entries.reserve(16 * mesh.tets.size());
    Eigen::VectorXd right = Eigen::VectorXd::Zero(rows);
    for (std::size_t n = 0; n < mesh.tets.size(); ++n) {
        const auto g = corner_gradients(mesh, n);
        const double volume = volume_of(mesh, n);
        for (std::size_t i = 0; i < 4; ++i) {
            const int r = row[static_cast<std::size_t>(mesh.tets[n][i])];
            if (r < 0) continue;
            for (std::size_t j = 0; j < 4; ++j) {
                const auto other = static_cast<std::size_t>(mesh.tets[n][j]);
                const double entry = volume * dot(g[i], g[j]);
                if (row[other] >= 0) {
                    entries.emplace_back(r, row[other], entry);
                } else {
                    right[r] -= entry * value[other];
                }
            }
        }
    }
    if (rows > 0) {
        Eigen::SparseMatrix<double> matrix(rows, rows);
        matrix.setFromTriplets(entries.begin(), entries.end());
        Eigen::ConjugateGradient<Eigen::SparseMatrix<double>, Eigen::Lower | Eigen::Upper> solver;
        solver.setTolerance(1e-12);
        const Eigen::VectorXd solution = solver.compute(matrix).solve(right);
        if (solver.info() != Eigen::Success || !solution.allFinite()) {
            return Problem{"E-CONVERGE", "The fibre directions did not settle",
                           "Mesh again with better elements"};
        }
        for (std::size_t i = 0; i < row.size(); ++i) {
            if (row[i] >= 0) value[i] = solution[row[i]];
        }
    }

    Point low = mesh.points[static_cast<std::size_t>(mesh.tets[0][0])], high = low;
    for (const auto& t : mesh.tets) {
        for (const auto corner : t) {
            for (std::size_t x = 0; x < 3; ++x) {
                low[x] = std::min(low[x], mesh.points[static_cast<std::size_t>(corner)][x]);
                high[x] = std::max(high[x], mesh.points[static_cast<std::size_t>(corner)][x]);
            }
        }
    }
    const double steepness_floor = 1e-6 / length(high - low);  // less than this is rounding, not a direction
    std::vector<Point> directions(mesh.tets.size());
    std::vector<bool> known(mesh.tets.size());
    for (std::size_t n = 0; n < mesh.tets.size(); ++n) {
        const auto g = corner_gradients(mesh, n);
        Point steepest{};
        // Differences from the first corner, so an even value gives exactly zero.
        const double first = value[static_cast<std::size_t>(mesh.tets[n][0])];
        for (std::size_t c = 1; c < 4; ++c) {
            steepest = steepest + (value[static_cast<std::size_t>(mesh.tets[n][c])] - first) * g[c];
        }
        const double steepness = length(steepest);
        if (steepness < steepness_floor) continue;
        directions[n] = (1.0 / steepness) * steepest;
        known[n] = true;
    }
    if (const auto missing = fill_from_neighbours(mesh, directions, known); missing > 0) {
        return Problem{"E-SHAPE", std::format("{} elements are not connected to both ends", missing),
                       "Join the pieces, or choose ends that every piece reaches"};
    }
    return directions;
}

}  // namespace matrix::geometry
