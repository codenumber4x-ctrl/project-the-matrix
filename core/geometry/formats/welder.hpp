#pragma once

#include <functional>
#include <unordered_map>
#include <vector>

#include "core/geometry/shapes.hpp"

namespace matrix::geometry::formats {

struct PointHash {
    std::size_t operator()(const Point& p) const {
        std::size_t seed = 0;
        for (const double x : p) seed = seed * 1000003U ^ std::hash<double>{}(x);
        return seed;
    }
};

/// Gives corners at exactly the same place one number.
class Welder {
  public:
    std::int32_t add(Point p) {
        for (double& x : p) x += 0.0;  // -0 and 0 are the same place
        const auto [place, fresh] = numbers_.try_emplace(p, static_cast<std::int32_t>(points_.size()));
        if (fresh) points_.push_back(p);
        return place->second;
    }
    std::vector<Point> take() { return std::move(points_); }

  private:
    std::unordered_map<Point, std::int32_t, PointHash> numbers_;
    std::vector<Point> points_;
};

}  // namespace matrix::geometry::formats
