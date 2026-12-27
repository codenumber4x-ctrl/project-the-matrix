#include "core/geometry/mesh/fibres.hpp"

#include <algorithm>
#include <map>
#include <numeric>

#include "core/geometry/mesh/quality.hpp"
#include "core/geometry/mesh/select.hpp"
#include "tests/mesh_of.hpp"

using namespace matrix;
using geometry::cross;
using geometry::dot;
using geometry::length;
using geometry::Mesh;
using geometry::Point;

namespace {

std::size_t at(std::int32_t i) { return static_cast<std::size_t>(i); }

/// Laplace's equation solved apart from our code: other formula for the matrix (angles between
/// faces in place of gradients), and a plain solver written here.
struct Laplace {
    std::map<std::pair<std::int32_t, std::int32_t>, double>
        links;  ///< how strongly two points pull on each other
    std::vector<char> held;
    std::vector<double> value;

    Laplace(const Mesh& mesh, const std::vector<std::int32_t>& start, const std::vector<std::int32_t>& end)
        : held(mesh.points.size()), value(mesh.points.size()) {
        constexpr std::array<std::array<std::size_t, 4>, 6> kPairs{
            {{0, 1, 2, 3}, {0, 2, 1, 3}, {0, 3, 1, 2}, {1, 2, 0, 3}, {1, 3, 0, 2}, {2, 3, 0, 1}}};
        for (const auto& t : mesh.tets) {
            for (const auto& [i, j, k, l] : kPairs) {
                const Point& foot = mesh.points[at(t[k])];
                const Point edge = mesh.points[at(t[l])] - foot;
                const Point to_i = mesh.points[at(t[i])] - foot, to_j = mesh.points[at(t[j])] - foot;
                const Point a = to_i - (dot(to_i, edge) / dot(edge, edge)) * edge;
                const Point b = to_j - (dot(to_j, edge) / dot(edge, edge)) * edge;
                links[std::minmax(t[i], t[j])] += length(edge) * dot(a, b) / length(cross(a, b)) / 6.0;
            }
        }
        for (const auto i : start) held[at(i)] = 1;
        for (const auto i : end) held[at(i)] = 1, value[at(i)] = 1.0;
    }

    /// What is out of balance at each free point.
    [[nodiscard]] std::vector<double> imbalance(const std::vector<double>& u) const {
        std::vector<double> r(u.size());
        for (const auto& [pair, strength] : links) {
            const auto i = at(pair.first), j = at(pair.second);
            r[i] += strength * (u[j] - u[i]);
            r[j] += strength * (u[i] - u[j]);
        }
        for (std::size_t i = 0; i < r.size(); ++i) {
            if (held[i]) r[i] = 0.0;
        }
        return r;
    }

    void solve() {
        const auto inner = [](const auto& a, const auto& b) {
            return std::inner_product(a.begin(), a.end(), b.begin(), 0.0);
        };
        auto r = imbalance(value), p = r;
        const double first = inner(r, r);
        double now = first;
        for (int step = 0; step < 20'000 && now > 1e-26 * first; ++step) {
            // p is zero at held points, so this gives minus the matrix times p.
            const auto q = imbalance(p);
            const double alpha = now / -inner(p, q);
            for (std::size_t i = 0; i < p.size(); ++i) value[i] += alpha * p[i], r[i] += alpha * q[i];
            const double before = now;
            now = inner(r, r);
            for (std::size_t i = 0; i < p.size(); ++i) p[i] = r[i] + now / before * p[i];
        }
        REQUIRE(now <= 1e-26 * first);
    }
};

/// Steepest way inside an element, from the change of value along its three edges (Cramer's rule).
Point steepest(const Mesh& mesh, std::size_t n, const std::vector<double>& u) {
    const auto& t = mesh.tets[n];
    std::array<Point, 3> e;
    std::array<double, 3> d{};
    for (std::size_t i = 0; i < 3; ++i) {
        e[i] = mesh.points[at(t[i + 1])] - mesh.points[at(t[0])];
        d[i] = u[at(t[i + 1])] - u[at(t[0])];
    }
    const auto determinant = [](const Point& a, const Point& b, const Point& c) {
        return dot(a, cross(b, c));
    };
    const double whole = determinant(e[0], e[1], e[2]);
    Point g{};
    for (std::size_t x = 0; x < 3; ++x) {
        auto rows = e;
        for (std::size_t i = 0; i < 3; ++i) rows[i][x] = d[i];
        g[x] = determinant(rows[0], rows[1], rows[2]) / whole;
    }
    return g;
}

}  // namespace

TEST_CASE("TST-GEO-111 fibres of the long head of the right biceps", "[fibres]") {
    static const auto mesh = tests::mesh_of(tests::body_part("FJ1478"), 6.0, 0.5);
    const auto axis = geometry::long_axis(mesh.points);
    const auto start = geometry::select_along(mesh.points, axis, 0.0, 0.1);
    const auto end = geometry::select_along(mesh.points, axis, 0.9, 1.0);
    const auto result = geometry::make_fibres(mesh, start, end);
    if (!result) FAIL(result.problem().text);
    const auto& fibres = result.value();

    REQUIRE(fibres.size() == mesh.tets.size());
    CHECK(std::ranges::all_of(fibres, [](const Point& f) { return std::abs(length(f) - 1.0) < 1e-12; }));
    double along = 0.0;
    for (const auto& f : fibres) along += dot(f, axis) / static_cast<double>(fibres.size());
    CHECK(along > 0.9);  // from start to end, not the other way

    SECTION("they are the steepest way of an independently solved Laplace equation") {
        Laplace check(mesh, start, end);
        check.solve();
        const auto [low, high] = std::ranges::minmax(check.value);
        CHECK(low > -1e-9);  // a smooth value has no peak between the ends
        CHECK(high < 1.0 + 1e-9);

        // Rebuild each element's change of value along OUR direction. If our direction is right,
        // nothing is lost, and the sum over all elements is in balance at every free point.
        std::vector<double> balance(mesh.points.size()), traffic(mesh.points.size());
        double largest_angle = 0.0;
        std::size_t even = 0;
        for (std::size_t n = 0; n < mesh.tets.size(); ++n) {
            const Point g = steepest(mesh, n, check.value);
            const auto& t = mesh.tets[n];
            if (std::ranges::all_of(t, [&](std::int32_t i) { return check.held[at(i)] != 0; })) {
                ++even;  // inside an end, where the value does not change
                continue;
            }
            largest_angle = std::max(largest_angle, length(cross(fibres[n], g)) / length(g));
            const Point flow = dot(fibres[n], g) * fibres[n];
            for (std::size_t c = 0; c < 4; ++c) {
                std::array<Point, 3> others;
                for (std::size_t k = 0, o = 0; k < 4; ++k) {
                    if (k != c) others[o++] = mesh.points[at(t[k])];
                }
                Point area = 0.5 * cross(others[1] - others[0], others[2] - others[0]);
                if (dot(area, mesh.points[at(t[c])] - others[0]) < 0.0) area = -1.0 * area;
                const double through = dot(flow, area) / 3.0;
                balance[at(t[c])] += through;
                traffic[at(t[c])] += std::abs(through);
            }
        }
        double worst = 0.0;
        for (std::size_t i = 0; i < balance.size(); ++i) {
            if (check.held[i] || traffic[i] == 0.0) continue;
            worst = std::max(worst, std::abs(balance[i]) / traffic[i]);
        }
        INFO("largest angle " << largest_angle << " rad, worst imbalance " << worst
                              << ", elements inside ends " << even);
        CHECK(largest_angle < 1e-6);
        CHECK(worst < 1e-6);
        CHECK(even > 0);
    }

    SECTION("little flow leaves through the sides") {
        const auto skin = geometry::surface_of(mesh);
        std::map<geometry::Triangle, std::size_t> owner;
        for (std::size_t n = 0; n < mesh.tets.size(); ++n) {
            for (std::size_t skip = 0; skip < 4; ++skip) {
                geometry::Triangle face{};
                for (std::size_t k = 0, o = 0; k < 4; ++k) {
                    if (k != skip) face[o++] = mesh.tets[n][k];
                }
                std::ranges::sort(face);
                owner[face] = n;
            }
        }
        std::vector<char> in_end(mesh.points.size());
        for (const auto* side : {&start, &end}) {
            for (const auto i : *side) in_end[at(i)] = 1;
        }
        double outward = 0.0, area = 0.0;
        for (auto face : skin.triangles) {
            if (std::ranges::any_of(face, [&](std::int32_t i) { return in_end[at(i)] != 0; })) continue;
            const Point normal = 0.5 * cross(mesh.points[at(face[1])] - mesh.points[at(face[0])],
                                             mesh.points[at(face[2])] - mesh.points[at(face[0])]);
            std::ranges::sort(face);
            outward += std::abs(dot(fibres[owner.at(face)], normal));
            area += length(normal);
        }
        REQUIRE(area > 0.0);
        INFO("mean share of the direction that points through the sides: " << outward / area);
        CHECK(outward / area < 0.1);
    }

    SECTION("swapped ends turn every direction round, and a turned muscle turns them with it") {
        const auto back = geometry::make_fibres(mesh, end, start);
        REQUIRE(back.ok());
        auto turned = mesh;
        const auto turn = [](const Point& p) { return Point{p[1], p[2], p[0]}; };
        for (auto& p : turned.points) p = 3.0 * turn(p) + Point{1.0, -2.0, 0.5};
        const auto with_it = geometry::make_fibres(turned, start, end);
        REQUIRE(with_it.ok());
        double largest = 0.0;
        for (std::size_t n = 0; n < fibres.size(); ++n) {
            largest = std::max(
                {largest, length(back.value()[n] + fibres[n]), length(with_it.value()[n] - turn(fibres[n]))});
        }
        CHECK(largest < 1e-6);
    }

    SECTION("ends that make no sense are refused") {
        CHECK(geometry::make_fibres(mesh, {}, end).problem().code == "E-INPUT");
        CHECK(geometry::make_fibres(mesh, start, {}).problem().code == "E-INPUT");
        CHECK(geometry::make_fibres(mesh, start, start).problem().code == "E-INPUT");
        CHECK(geometry::make_fibres(mesh, {-1}, end).problem().code == "E-INPUT");
        CHECK(geometry::make_fibres(mesh, start, {2'000'000'000}).problem().code == "E-INPUT");
        CHECK(geometry::make_fibres({}, start, end).problem().code == "E-INPUT");
    }

    SECTION("a loose piece is not given a made-up direction") {
        auto two = mesh;  // a second muscle that touches neither end
        const auto shift = static_cast<std::int32_t>(two.points.size());
        for (const auto& p : mesh.points) two.points.push_back(p + Point{0.2, 0.0, 0.0});
        for (const auto& t : mesh.tets)
            two.tets.push_back({t[0] + shift, t[1] + shift, t[2] + shift, t[3] + shift});
        const auto refused = geometry::make_fibres(two, start, end);
        REQUIRE_FALSE(refused.ok());
        CHECK(refused.problem().code == "E-SHAPE");
        CHECK(refused.problem().text.starts_with(std::to_string(mesh.tets.size())));
    }
}
