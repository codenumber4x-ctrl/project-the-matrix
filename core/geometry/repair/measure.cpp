#include "core/geometry/repair/measure.hpp"

#include <algorithm>
#include <limits>
#include <thread>

#include "core/geometry/repair/find.hpp"

namespace matrix::geometry {
namespace {

struct Ball {
    Point centre;
    double radius;
};

/// Largest distance from the corners of `from` to `to`.
double one_way(const Surface& from, const Surface& to) {
    const auto corner = [&](const Triangle& t, std::size_t i) {
        return to.points[static_cast<std::size_t>(t[i])];
    };
    std::vector<Ball> balls;
    for (const auto& t : to.triangles) {
        const Point centre = (1.0 / 3.0) * (corner(t, 0) + corner(t, 1) + corner(t, 2));
        balls.push_back({centre, std::max({length(corner(t, 0) - centre), length(corner(t, 1) - centre),
                                           length(corner(t, 2) - centre)})});
    }
    std::vector<bool> used(from.points.size());
    for (const auto& t : from.triangles) {
        for (const auto i : t) used[static_cast<std::size_t>(i)] = true;
    }

    const std::size_t workers = std::clamp<std::size_t>(std::thread::hardware_concurrency(), 1, 8);
    std::vector<double> worst(workers);
    {
        std::vector<std::jthread> threads;
        for (std::size_t w = 0; w < workers; ++w) {
            threads.emplace_back([&, w] {
                std::size_t guess = 0;  // the last nearest triangle is a good first try for the next point
                for (std::size_t i = w; i < from.points.size(); i += workers) {
                    if (!used[i]) continue;
                    const auto to_triangle = [&](std::size_t n) {
                        const auto& t = to.triangles[n];
                        return distance(from.points[i], corner(t, 0), corner(t, 1), corner(t, 2));
                    };
                    double nearest = to_triangle(guess);
                    for (std::size_t n = 0; n < balls.size() && nearest > worst[w]; ++n) {
                        const double reach = nearest + balls[n].radius;
                        const Point apart = from.points[i] - balls[n].centre;
                        if (dot(apart, apart) >= reach * reach) continue;
                        if (const double d = to_triangle(n); d < nearest) nearest = d, guess = n;
                    }
                    worst[w] = std::max(worst[w], nearest);
                }
            });
        }
    }
    return *std::ranges::max_element(worst);
}

}  // namespace

double distance(const Point& p, const Point& a, const Point& b, const Point& c) {
    const auto to_edge = [&](const Point& u, const Point& v) {
        const Point along = v - u;
        const double size = dot(along, along);
        const double t = size > 0.0 ? std::clamp(dot(p - u, along) / size, 0.0, 1.0) : 0.0;
        return length(p - (u + t * along));
    };
    const Point normal = cross(b - a, c - a);
    const double size = dot(normal, normal);
    if (size > 0.0 && dot(cross(b - a, p - a), normal) >= 0.0 && dot(cross(c - b, p - b), normal) >= 0.0 &&
        dot(cross(a - c, p - c), normal) >= 0.0) {
        return std::abs(dot(p - a, normal)) / std::sqrt(size);
    }
    return std::min({to_edge(a, b), to_edge(b, c), to_edge(c, a)});
}

Change measure_change(const Surface& before, const Surface& after) {
    if (before.triangles.empty() || after.triangles.empty())
        return {std::numeric_limits<double>::infinity(), -1.0};
    const double old_volume = std::abs(find_problems(before).volume_m3);
    return {std::max(one_way(before, after), one_way(after, before)),
            (find_problems(after).volume_m3 - old_volume) / old_volume};
}

}  // namespace matrix::geometry
