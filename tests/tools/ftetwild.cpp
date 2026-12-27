#include <algorithm>
#include <limits>

#include "core/geometry/mesh/quality.hpp"
#include "core/geometry/repair/find.hpp"
#include "core/geometry/repair/measure.hpp"
#include "tests/mesh_of.hpp"

using namespace matrix;
using geometry::Mesh;
using geometry::Surface;

namespace {

/// Largest distance from the corners of one surface to another, trying every pair.
double farthest_from(const Surface& from, const Surface& to) {
    std::vector<bool> used(from.points.size());
    for (const auto& t : from.triangles) {
        for (const auto i : t) used[static_cast<std::size_t>(i)] = true;
    }
    const auto corner = [&](std::int32_t i) { return to.points[static_cast<std::size_t>(i)]; };
    double largest = 0.0;
    for (std::size_t i = 0; i < from.points.size(); ++i) {
        if (!used[i]) continue;
        double nearest = std::numeric_limits<double>::infinity();
        for (const auto& t : to.triangles) {
            nearest = std::min(nearest,
                               geometry::distance(from.points[i], corner(t[0]), corner(t[1]), corner(t[2])));
        }
        largest = std::max(largest, nearest);
    }
    return largest;
}

/// Checks a mesh against the whole shape it stands for.
void check_mesh(const Mesh& mesh, const Surface& whole, double max_move_mm) {
    const auto quality = geometry::check_quality(mesh);
    CHECK(quality.inverted.empty());
    CHECK(quality.worst_shape > 0.05);
    const auto skin = geometry::surface_of(mesh);
    CHECK(geometry::find_problems(skin).closed());
    CHECK(std::abs(quality.volume_m3 / geometry::find_problems(whole).volume_m3 - 1.0) < 0.01);
    CHECK(farthest_from(skin, whole) <= max_move_mm * 1e-3);
    // The other way round there is no promise: thin tips are cut back. The number is shown, not judged.
    WARN("volume changed by " << 100.0 * (quality.volume_m3 / geometry::find_problems(whole).volume_m3 - 1.0)
                              << " %, new surface is off by " << farthest_from(skin, whole) * 1e3
                              << " mm at most, both ways "
                              << geometry::measure_change(whole, skin).largest_move_m * 1e3 << " mm, allowed "
                              << max_move_mm << " mm, " << mesh.tets.size() << " elements");
}

/// Removes `count` triangles that touch each other.
Surface with_hole(Surface surface, std::size_t count) {
    const auto start = surface.points[static_cast<std::size_t>(surface.triangles[0][0])];
    std::ranges::sort(surface.triangles, {}, [&](const geometry::Triangle& t) {
        return geometry::length(surface.points[static_cast<std::size_t>(t[0])] - start);
    });
    surface.triangles.erase(surface.triangles.begin(),
                            surface.triangles.begin() + static_cast<std::ptrdiff_t>(count));
    return surface;
}

}  // namespace

TEST_CASE("fTetWild meshes the right humerus", "[ftetwild]") {
    const auto bone = tests::body_part("FJ3368");
    check_mesh(tests::mesh_of(bone, 5.0, 0.25), bone, 0.25);
}

TEST_CASE("fTetWild meshes the long head of the right biceps", "[ftetwild]") {
    const auto muscle = tests::body_part("FJ1478");
    check_mesh(tests::mesh_of(muscle, 5.0, 0.25), muscle, 0.25);
}

TEST_CASE("fTetWild meshes the short head of the right biceps", "[ftetwild]") {
    const auto muscle = tests::body_part("FJ1512");
    check_mesh(tests::mesh_of(muscle, 5.0, 0.25), muscle, 0.25);
}

TEST_CASE("fTetWild closes holes", "[ftetwild]") {
    const auto bone = tests::body_part("FJ3368");
    const auto holed = with_hole(bone, 8);
    REQUIRE(geometry::find_problems(holed).open_edges > 0);
    // Above the hole the new surface is free, so only volume and closedness can be compared.
    const auto mesh = tests::mesh_of(holed, 5.0, 0.25);
    const auto quality = geometry::check_quality(mesh);
    CHECK(quality.inverted.empty());
    CHECK(geometry::find_problems(geometry::surface_of(mesh)).closed());
    CHECK(std::abs(quality.volume_m3 / geometry::find_problems(bone).volume_m3 - 1.0) < 0.01);
}
