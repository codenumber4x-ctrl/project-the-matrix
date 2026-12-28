#include "core/geometry/repair/fix.hpp"

#include <algorithm>
#include <format>
#include <limits>
#include <map>
#include <numbers>
#include <numeric>
#include <set>
#include <unordered_map>

#include "core/geometry/repair/holes.hpp"

namespace matrix::geometry {
namespace {

using Index = std::size_t;
Index at(std::int32_t i) { return static_cast<Index>(i); }

/// The shape while it is repaired. Each triangle knows where it came from, so that the change can be measured
/// against the same part of the old shape.
struct Work {
    Surface surface;
    std::vector<Index> from;

    void keep(const std::vector<bool>& kept) {
        Index next = 0;
        for (Index i = 0; i < kept.size(); ++i) {
            if (!kept[i]) continue;
            surface.triangles[next] = surface.triangles[i];
            from[next++] = from[i];
        }
        surface.triangles.resize(next);
        from.resize(next);
    }
};

Triangle sorted(Triangle t) {
    std::ranges::sort(t);
    return t;
}

/// Triangles with two equal corners, and all but the first of equal ones.
std::pair<std::size_t, std::size_t> remove_broken(Work& work) {
    std::set<Triangle> seen;
    std::vector<bool> kept;
    std::size_t lines = 0, doubles = 0;
    for (const auto& t : work.surface.triangles) {
        const bool line = t[0] == t[1] || t[1] == t[2] || t[2] == t[0];
        const bool twice = !line && !seen.insert(sorted(t)).second;
        lines += line;
        doubles += twice;
        kept.push_back(!line && !twice);
    }
    work.keep(kept);
    return {lines, doubles};
}

/// For each triangle, the number of its piece. Pieces hang together by points.
std::vector<Index> pieces_of(const Surface& surface) {
    std::vector<Index> parent(surface.points.size());
    std::iota(parent.begin(), parent.end(), Index{0});
    const auto root = [&](Index i) {
        while (parent[i] != i) i = parent[i] = parent[parent[i]];
        return i;
    };
    for (const auto& t : surface.triangles) {
        parent[root(at(t[1]))] = root(at(t[0]));
        parent[root(at(t[2]))] = root(at(t[0]));
    }
    std::vector<Index> pieces;
    for (const auto& t : surface.triangles) pieces.push_back(root(at(t[0])));
    return pieces;
}

std::pair<std::size_t, double> remove_small_pieces(Work& work, double smallest_m) {
    const auto pieces = pieces_of(work.surface);
    std::map<Index, std::pair<Point, Point>> boxes;
    for (Index i = 0; i < pieces.size(); ++i) {
        for (const auto corner : work.surface.triangles[i]) {
            const Point& p = work.surface.points[at(corner)];
            auto& [low, high] = boxes.try_emplace(pieces[i], p, p).first->second;
            for (Index x = 0; x < 3; ++x) low[x] = std::min(low[x], p[x]), high[x] = std::max(high[x], p[x]);
        }
    }
    const auto size = [](const auto& box) { return length(box.second.second - box.second.first); };
    double largest_kept = 0.0, largest_gone = 0.0;
    for (const auto& box : boxes) largest_kept = std::max(largest_kept, size(box));
    std::set<Index> gone;
    for (const auto& box : boxes) {
        if (size(box) >= smallest_m || size(box) == largest_kept) continue;  // never the whole shape
        gone.insert(box.first);
        largest_gone = std::max(largest_gone, size(box));
    }
    if (!gone.empty()) {
        std::vector<bool> kept;
        for (const auto piece : pieces) kept.push_back(!gone.contains(piece));
        work.keep(kept);
    }
    return {gone.size(), largest_gone};
}

/// Turns triangles until neighbours agree. Gives the group of each triangle, whose members now agree, and
/// how many were turned.
struct Agreed {
    std::vector<Index> group;
    std::vector<bool> turned;
};
Agreed agree(const Surface& surface) {
    std::map<std::pair<std::int32_t, std::int32_t>, std::vector<Index>> edges;
    for (Index i = 0; i < surface.triangles.size(); ++i) {
        const auto& t = surface.triangles[i];
        for (Index c = 0; c < 3; ++c) edges[std::minmax(t[c], t[(c + 1) % 3])].push_back(i);
    }
    const auto forward = [&](Index i, std::int32_t a, std::int32_t b) {
        const auto& t = surface.triangles[i];
        return (t[0] == a && t[1] == b) || (t[1] == a && t[2] == b) || (t[2] == a && t[0] == b);
    };
    constexpr auto none = std::numeric_limits<Index>::max();
    Agreed result{std::vector<Index>(surface.triangles.size(), none),
                  std::vector<bool>(surface.triangles.size(), false)};
    for (Index first = 0; first < surface.triangles.size(); ++first) {
        if (result.group[first] != none) continue;
        std::vector<Index> members;
        members.push_back(first);
        result.group[first] = first;
        std::size_t turned = 0;
        for (Index m = 0; m < members.size(); ++m) {
            const auto i = members[m];
            const auto& t = surface.triangles[i];
            for (Index c = 0; c < 3; ++c) {
                const auto a = t[c], b = t[(c + 1) % 3];
                const auto& both = edges[std::minmax(a, b)];
                if (both.size() != 2) continue;  // a hole, or an edge that says nothing about its neighbours
                const auto other = both[0] == i ? both[1] : both[0];
                if (result.group[other] != none) continue;
                result.group[other] = first;
                result.turned[other] = result.turned[i] != (forward(i, a, b) == forward(other, a, b));
                turned += result.turned[other];
                members.push_back(other);
            }
        }
        if (2 * turned > members.size()) {  // the first one was the odd one out
            for (const auto i : members) result.turned[i] = !result.turned[i];
        }
    }
    return result;
}

/// How often the triangles `these` go around a point: 1 inside, 0 outside (sum of solid angles).
double turns_around(const Point& p, const Surface& surface, const std::vector<Index>& these) {
    double angle = 0.0;
    for (const auto i : these) {
        const auto& t = surface.triangles[i];
        const Point a = surface.points[at(t[0])] - p, b = surface.points[at(t[1])] - p,
                    c = surface.points[at(t[2])] - p;
        const double la = length(a), lb = length(b), lc = length(c);
        angle += 2.0 * std::atan2(dot(a, cross(b, c)),
                                  la * lb * lc + dot(a, b) * lc + dot(b, c) * la + dot(c, a) * lb);
    }
    return angle / (4.0 * std::numbers::pi);
}

void turn(Triangle& t) { std::swap(t[1], t[2]); }

/// Turns groups that lie inside out. A closed group inside another one is a hollow, and keeps its direction.
std::size_t turn_outwards(Surface& surface, const std::vector<Index>& group) {
    std::map<Index, std::vector<Index>> members;
    for (Index i = 0; i < group.size(); ++i) members[group[i]].push_back(i);
    std::size_t turned = 0;
    std::vector<const std::vector<Index>*> inside_out;
    for (const auto& [first, list] : members) {
        const Point origin = surface.points[at(surface.triangles[first][0])];
        double volume = 0.0;
        for (const auto i : list) {
            const auto& t = surface.triangles[i];
            volume += dot(surface.points[at(t[0])] - origin,
                          cross(surface.points[at(t[1])] - origin, surface.points[at(t[2])] - origin));
        }
        if (volume < 0.0) inside_out.push_back(&list);
    }
    for (const auto* list : inside_out) {
        const Point p = surface.points[at(surface.triangles[list->front()][0])];
        const bool hollow = std::ranges::any_of(members, [&](const auto& other) {
            return &other.second != list && std::abs(turns_around(p, surface, other.second)) > 0.5;
        });
        if (hollow) continue;
        for (const auto i : *list) turn(surface.triangles[i]);
        turned += list->size();
    }
    return turned;
}

}  // namespace

void drop_unused_points(Surface& surface) {
    std::vector<std::int32_t> place(surface.points.size(), -1);
    std::vector<Point> points;
    for (auto& t : surface.triangles) {
        for (auto& corner : t) {
            auto& here = place[at(corner)];
            if (here < 0)
                here = static_cast<std::int32_t>(points.size()), points.push_back(surface.points[at(corner)]);
            corner = here;
        }
    }
    surface.points = std::move(points);
}

std::pair<std::size_t, double> join_points(Surface& surface, double distance_m) {
    using Cell = std::array<long long, 3>;
    // Only points in the same or a neighbouring cell of a grid can be close enough.
    std::map<Cell, std::vector<std::int32_t>> cells;
    const auto cell_of = [&](const Point& p) {
        Cell cell{};
        for (Index x = 0; x < 3; ++x) cell[x] = static_cast<long long>(std::floor(p[x] / distance_m));
        return cell;
    };
    std::vector<std::int32_t> place(surface.points.size());
    std::vector<Point> points;
    double largest = 0.0;
    for (Index i = 0; i < surface.points.size(); ++i) {
        const Point& p = surface.points[i];
        const Cell home = cell_of(p);
        std::int32_t found = -1;
        for (int n = 0; n < 27 && found < 0; ++n) {
            const auto cell = cells.find({home[0] + n % 3 - 1, home[1] + n / 3 % 3 - 1, home[2] + n / 9 - 1});
            if (cell == cells.end()) continue;
            for (const auto other : cell->second) {
                const double apart = length(points[at(other)] - p);
                if (apart > distance_m) continue;
                found = other;
                largest = std::max(largest, apart);
                break;
            }
        }
        if (found < 0) {
            found = static_cast<std::int32_t>(points.size());
            points.push_back(p);
            cells[home].push_back(found);
        }
        place[i] = found;
    }
    const auto joined = surface.points.size() - points.size();
    surface.points = std::move(points);
    for (auto& t : surface.triangles) {
        for (auto& corner : t) corner = place[at(corner)];
    }
    return {joined, largest};
}

Outcome<Repaired> repair_shape(const Surface& surface, const RepairOptions& options) {
    if (surface.triangles.empty()) return Problem{"E-SHAPE", "The shape has no triangles", "Import it again"};
    Repaired result{.surface = {}, .report = {}};
    auto& report = result.report;
    report.before = find_problems(surface);
    const double size = length(report.before.high - report.before.low);
    if (!(size > 0.0)) return Problem{"E-SHAPE", "The shape has no size", "Import it again"};
    report.used = options;
    const auto standard = [&](double& value, double share) {
        if (value == 0.0) value = share * size;
    };
    standard(report.used.join_m, 1e-6);
    standard(report.used.largest_hole_m, 0.05);
    standard(report.used.smallest_piece_m, 0.01);
    standard(report.used.max_move_m, 0.001);
    if (std::min({report.used.join_m, report.used.largest_hole_m, report.used.smallest_piece_m,
                  report.used.max_move_m}) < 0.0) {
        return Problem{"E-INPUT", "A limit is below zero", "Give a length above 0, or leave it out"};
    }

    Work work{.surface = surface, .from = std::vector<Index>(surface.triangles.size())};
    std::iota(work.from.begin(), work.from.end(), Index{0});
    const auto note = [&](std::string what, std::size_t count, std::string detail) {
        if (count > 0) report.steps.push_back({std::move(what), count, std::move(detail)});
    };
    const auto mm = [](double metres) { return std::format("{:.3g} mm", 1e3 * metres); };

    drop_unused_points(work.surface);
    const auto [joined, moved_m] = join_points(work.surface, report.used.join_m);
    note("points joined with a neighbour", joined, "moved by " + mm(moved_m) + " at most");
    const auto [lines, doubles] = remove_broken(work);
    note("triangles without area removed", lines, "two of their corners were the same point");
    note("double triangles removed", doubles, "the first of each stays");
    const auto [pieces, largest_piece] = remove_small_pieces(work, report.used.smallest_piece_m);
    note("small loose pieces removed", pieces, "the largest was " + mm(largest_piece) + " wide");
    if (work.surface.triangles.empty()) {
        return Problem{"E-SHAPE", "Nothing is left after broken triangles were removed", "Import it again"};
    }

    auto agreed = agree(work.surface);
    std::size_t turned = 0;
    for (Index i = 0; i < agreed.turned.size(); ++i) {
        if (agreed.turned[i]) turn(work.surface.triangles[i]), ++turned;
    }
    for (const auto& hole : find_holes(work.surface)) {
        if (hole.width_m > report.used.largest_hole_m) continue;
        const auto patch = fill_hole(work.surface, hole);
        if (patch.empty()) continue;
        note("hole filled", 1,
             std::format("{} edges, {} wide, with {} triangles", hole.corners.size(), mm(hole.width_m),
                         patch.size()));
        work.surface.triangles.insert(work.surface.triangles.end(), patch.begin(), patch.end());
        agreed.group.insert(agreed.group.end(), patch.size(), agreed.group[hole.neighbour]);
    }
    note("triangles turned to agree with their neighbours", turned, "they faced the other way");
    note("triangles turned outwards", turn_outwards(work.surface, agreed.group),
         "a whole skin was inside out");
    drop_unused_points(work.surface);

    Surface same_part;
    same_part.points = surface.points;
    for (const auto i : work.from) same_part.triangles.push_back(surface.triangles[i]);
    report.change = measure_change(same_part, work.surface);
    report.change.largest_move_m = std::max(report.change.largest_move_m, moved_m);
    report.after = find_problems(work.surface);
    report.left = problems_of(report.after);
    if (report.change.largest_move_m > report.used.max_move_m) {
        return Problem{"E-SHAPE",
                       std::format("The repair would move the surface by {}, and {} is allowed",
                                   mm(report.change.largest_move_m), mm(report.used.max_move_m)),
                       "Allow a larger change, or join points over a shorter distance"};
    }
    result.surface = std::move(work.surface);
    return result;
}

}  // namespace matrix::geometry
