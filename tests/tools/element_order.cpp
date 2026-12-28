#include "core/geometry/repair/find.hpp"
#include "tests/mesh_of.hpp"

using namespace matrix;
using geometry::Point;

TEST_CASE("TST-ADP-109: every element of a meshed femur has a positive volume", "[ftetwild]") {
    const auto bone = tests::body_part("FJ3365");
    const auto mesh = tests::mesh_of(bone, 8.0, 0.8);
    // Written out here, not taken from the program: a sixth of (b - a) . ((c - a) x (d - a)), which is above
    // zero when b, c, and d run counter-clockwise seen from a's far side. FEBio and Gmsh ask for this order.
    std::size_t not_positive = 0;
    double sum_m3 = 0.0;
    for (const auto& tet : mesh.tets) {
        const auto edge = [&](std::size_t corner) {
            const Point& p = mesh.points[static_cast<std::size_t>(tet[corner])];
            const Point& a = mesh.points[static_cast<std::size_t>(tet[0])];
            return std::array{p[0] - a[0], p[1] - a[1], p[2] - a[2]};
        };
        const auto [ax, ay, az] = edge(1);
        const auto [bx, by, bz] = edge(2);
        const auto [cx, cy, cz] = edge(3);
        const double volume_m3 =
            (ax * (by * cz - bz * cy) + ay * (bz * cx - bx * cz) + az * (bx * cy - by * cx)) / 6.0;
        not_positive += !(volume_m3 > 0.0);
        sum_m3 += volume_m3;
    }
    // The makers of the scan state the volume of its surface.
    const double stated_m3 = 1e-6 * tests::stated_by_makers("FJ3365").volume_cm3;
    WARN(mesh.tets.size() << " elements, " << not_positive << " not above zero, together " << 1e6 * sum_m3
                          << " cm3, the surface " << 1e6 * stated_m3 << " cm3");
    CHECK(not_positive == 0);
    CHECK(std::abs(sum_m3 / stated_m3 - 1.0) < 0.01);
}
