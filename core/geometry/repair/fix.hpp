#pragma once

#include <string>
#include <vector>

#include "core/geometry/repair/find.hpp"
#include "core/geometry/repair/measure.hpp"

namespace matrix::geometry {

/// Limits for a repair. 0 means: chosen from the size of the shape.
struct RepairOptions {
    double join_m = 0.0;            ///< points closer than this become one. Standard: 1/1,000,000 of the size
    double largest_hole_m = 0.0;    ///< holes up to this width are filled. Standard: 1/20 of the size
    double smallest_piece_m = 0.0;  ///< loose pieces below this size are removed. Standard: 1/100 of the size
    double max_move_m = 0.0;        ///< more than this is refused. Standard: 1/1000 of the size
};

struct RepairStep {
    std::string what;  ///< in words, such as "points joined"
    std::size_t count = 0;
    std::string detail{};
};

struct RepairReport {
    RepairOptions used;
    std::vector<RepairStep> steps;  ///< every change, in order. Empty if nothing was wrong
    SurfaceReport before, after;
    std::vector<Problem> left;  ///< what is still wrong
    Change change;              ///< without the pieces that were removed
};

struct Repaired {
    Surface surface;
    RepairReport report;
};

/// Joins equal points, removes broken triangles and small loose pieces, turns triangles outwards, and fills
/// small holes. Crossing triangles are not looked for yet. Works on a copy.
Outcome<Repaired> repair_shape(const Surface& surface, const RepairOptions& options);

/// Takes out points that no triangle uses. The others keep their order of use.
void drop_unused_points(Surface& surface);

/// Points closer than this become one. Gives how many are gone, and the farthest that one was moved.
std::pair<std::size_t, double> join_points(Surface& surface, double distance_m);

}  // namespace matrix::geometry
