#include <algorithm>
#include <cmath>
#include <format>
#include <map>

#include "core/pictures/picture.hpp"

namespace matrix::pictures {
namespace {

/// The body stands upright: z is up, and its nose points to -y. From where the camera looks:
const std::map<std::string, Point> kViews{
    {"front", {{0, -1, 0}}}, {"back", {{0, 1, 0}}},   {"left", {{1, 0, 0}}},       {"right", {{-1, 0, 0}}},
    {"above", {{0, 0, 1}}},  {"below", {{0, 0, -1}}}, {"corner", {{0.7, -1, 0.5}}}};
constexpr double kMargin = 1.1;

Point between(const Point& a, const Point& b, double share) { return a + share * (b - a); }

/// The smaller half angle of the picture, so that a ball around all parts fits in.
double half_angle(const Setup& setup) {
    const double across = setup.camera.film_width_m / setup.camera.focal_length_m / 2;
    return std::atan(across * std::min(1.0, static_cast<double>(setup.height) / setup.width));
}

}  // namespace

Stand stand_of(const Setup& setup, const Extent& extent, double time_s) {
    const auto& camera = setup.camera;
    const double radius = std::max(extent.radius(), 1e-9) * kMargin;
    Stand stand{.place = {},
                .look_at = camera.look_at.value_or(extent.middle()),
                .up = camera.up,
                .height_m = camera.height_m > 0 ? camera.height_m : 2 * radius};
    if (!camera.path.empty()) {
        const auto after = std::ranges::upper_bound(camera.path, time_s, {}, &Camera::Stop::time_s);
        if (after == camera.path.begin() || after == camera.path.end()) {
            const auto& stop = after == camera.path.begin() ? camera.path.front() : camera.path.back();
            return stand.place = stop.place, stand.look_at = stop.look_at, stand;
        }
        const auto before = after - 1;
        const double share = (time_s - before->time_s) / (after->time_s - before->time_s);
        stand.place = between(before->place, after->place, share);
        stand.look_at = between(before->look_at, after->look_at, share);
        return stand;
    }
    if (camera.place) return stand.place = *camera.place, stand;
    const auto direction = kViews.at(camera.view);
    const double away = radius / std::sin(half_angle(setup)) / geometry::length(direction);
    stand.place = stand.look_at + away * direction;
    // Looking straight along `up`, no direction would be up in the picture.
    if (geometry::length(geometry::cross(direction, stand.up)) < 1e-6) stand.up = {{0, -direction[2], 0}};
    return stand;
}

Outcome<std::vector<double>> moments_of(const Setup& setup, const std::vector<double>& saved) {
    const auto& series = setup.series;
    const auto& path = setup.camera.path;
    if (saved.empty() && path.empty()) {
        return Problem{"E-INPUT", "Nothing moves here, so there is no series",
                       "Choose a run, or give the camera a path"};
    }
    const double first = series.from_s.value_or(saved.empty() ? path.front().time_s : saved.front());
    const double last = series.to_s.value_or(saved.empty() ? path.back().time_s : saved.back());
    std::vector<double> moments;
    if (series.every_s > 0) {
        const double count = std::floor((last - first) / series.every_s + 1e-6);
        if (count > 100'000)
            return Problem{"E-INPUT", std::format("This makes {:.0f} pictures", count), "Take longer steps"};
        for (int i = 0; i <= static_cast<int>(count); ++i) moments.push_back(first + i * series.every_s);
    } else if (saved.empty()) {
        return Problem{"E-INPUT", "A camera path needs a time between two pictures", "Set series.every"};
    } else {
        const double room = 1e-9 * std::max(1.0, std::abs(last));
        int number = 0;
        for (const double time : saved) {
            if (time < first - room || time > last + room) continue;
            if (number++ % series.each == 0) moments.push_back(time);
        }
    }
    if (moments.empty())
        return Problem{"E-INPUT", "No moment lies in this time", "Widen series.from and series.to"};
    return moments;
}

}  // namespace matrix::pictures
