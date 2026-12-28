#include "core/geometry/mesh/strain.hpp"

#include <Eigen/Dense>

namespace matrix::geometry {

std::vector<std::array<double, 2>> principal_strains(const Mesh& mesh, const std::vector<Point>& move_m) {
    std::vector<std::array<double, 2>> strains;
    strains.reserve(mesh.tets.size());
    for (const auto& tet : mesh.tets) {
        // The three edges from the first corner, before and after
        Eigen::Matrix3d before, after;
        const auto first = static_cast<std::size_t>(tet[0]);
        for (int edge = 0; edge < 3; ++edge) {
            const auto corner = static_cast<std::size_t>(tet[static_cast<std::size_t>(edge) + 1]);
            const Point old_edge = mesh.points[corner] - mesh.points[first];
            const Point new_edge = old_edge + (move_m[corner] - move_m[first]);
            before.col(edge) = Eigen::Vector3d::Map(old_edge.data());
            after.col(edge) = Eigen::Vector3d::Map(new_edge.data());
        }
        const Eigen::Matrix3d stretch = after * before.inverse();
        const Eigen::Vector3d stretches = Eigen::JacobiSVD<Eigen::Matrix3d>(stretch).singularValues();
        strains.push_back({stretches[2] - 1.0, stretches[0] - 1.0});
    }
    return strains;
}

}  // namespace matrix::geometry
