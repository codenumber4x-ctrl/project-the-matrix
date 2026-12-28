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

/// The smaller half angle of the picture, so that a ball around all parts fits in.
double half_angle(const Setup& setup) {
    const double across = setup.camera.film_width_m / setup.camera.focal_length_m / 2;
    return std::atan(across * std::min(1.0, static_cast<double>(setup.height) / setup.width));
}

}  // namespace

Stand stand_of(const Setup& setup, const Extent& extent) {
    const auto& camera = setup.camera;
    const double radius = std::max(extent.radius(), 1e-9) * kMargin;
    Stand stand{.place = {},
                .look_at = camera.look_at.value_or(extent.middle()),
                .up = camera.up,
                .height_m = camera.height_m > 0 ? camera.height_m : 2 * radius};
    if (camera.place) return stand.place = *camera.place, stand;
    const auto direction = kViews.at(camera.view);
    const double away = radius / std::sin(half_angle(setup)) / geometry::length(direction);
    stand.place = stand.look_at + away * direction;
    // Looking straight along `up`, no direction would be up in the picture.
    if (geometry::length(geometry::cross(direction, stand.up)) < 1e-6) stand.up = {{0, -direction[2], 0}};
    return stand;
}

}  // namespace matrix::pictures
