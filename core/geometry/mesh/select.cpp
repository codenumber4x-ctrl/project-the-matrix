#include "core/geometry/mesh/select.hpp"

#include <Eigen/Eigenvalues>
#include <algorithm>
#include <limits>

namespace matrix::geometry {

/// The direction in which the points are spread the most (first principal axis).
Point long_axis(const std::vector<Point>& points) {
    if (points.empty()) return {0.0, 0.0, 1.0};
    Point centre{};
    for (const auto& p : points) centre = centre + p;
    centre = (1.0 / static_cast<double>(points.size())) * centre;

    Eigen::Matrix3d spread = Eigen::Matrix3d::Zero();
    for (const auto& p : points) {
        const Point from_centre = p - centre;
        const Eigen::Map<const Eigen::Vector3d> v(from_centre.data());
        spread += v * v.transpose();
    }
    const Eigen::SelfAdjointEigenSolver<Eigen::Matrix3d> axes(spread);
    Eigen::Vector3d longest = axes.eigenvectors().col(2).normalized();  // sorted from small to large
    Eigen::Index largest = 0;
    longest.cwiseAbs().maxCoeff(&largest);
    if (longest[largest] < 0.0) longest = -longest;
    return {longest[0], longest[1], longest[2]};
}

std::vector<std::int32_t> select_along(const std::vector<Point>& points, const Point& direction, double from,
                                       double to) {
    double low = std::numeric_limits<double>::infinity(), high = -low;
    for (const auto& p : points) {
        low = std::min(low, dot(p, direction));
        high = std::max(high, dot(p, direction));
    }
    const double size = high > low ? high - low : 1.0;
    std::vector<std::int32_t> chosen;
    for (std::size_t i = 0; i < points.size(); ++i) {
        const double share = (dot(points[i], direction) - low) / size;
        if (share >= from && share <= to) chosen.push_back(static_cast<std::int32_t>(i));
    }
    return chosen;
}

}  // namespace matrix::geometry
