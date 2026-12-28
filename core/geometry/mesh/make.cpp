#include "core/geometry/mesh/make.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <format>

namespace matrix::geometry {
namespace {

std::vector<MesherInfo>& table() {
    static std::vector<MesherInfo> list;
    return list;
}

}  // namespace

void add_mesher(MesherInfo info) { table().push_back(std::move(info)); }
const std::vector<MesherInfo>& meshers() { return table(); }

Outcome<MesherInfo> find_mesher(const std::string& name) {
    std::string names;
    for (const auto& info : table()) {
        if (name.empty() || info.name == name) return info;
        names += (names.empty() ? "" : ", ") + info.name;
    }
    if (table().empty()) return Problem{"E-MISSING", "There is no mesher", "Run: pixi run -e tools ftetwild"};
    return Problem{"E-INPUT", std::format("There is no mesher called {}", name), "Use one of: " + names};
}

Outcome<MeshedShape> make_mesh(const Surface& surface, const MeshOptions& options, const Mesher& mesher) {
    using Clock = std::chrono::steady_clock;
    const auto start = Clock::now();
    MeshedShape result;
    result.before = find_problems(surface);
    result.before_problems = problems_of(result.before);
    const double diagonal = length(result.before.high - result.before.low);
    result.used = options;
    if (options.size_m == 0.0) result.used.size_m = diagonal / 20.0;
    if (options.max_change_m == 0.0) result.used.max_change_m = diagonal / 1000.0;

    const auto wanted = static_cast<std::size_t>(std::max<std::ptrdiff_t>(
        1, std::ranges::count_if(piece_sizes_m(surface),
                                 [&](double size_m) { return size_m >= result.used.size_m; })));
    constexpr int most_tries = 3;
    Surface skin;
    for (std::size_t pieces = 0; result.tries == 0 || pieces > wanted;) {
        if (result.tries == most_tries) {
            return Problem{
                "E-MESH",
                std::format("The mesh has {} pieces, but the shape has {} of this size", pieces, wanted),
                "Use smaller elements, or a smaller allowed change"};
        }
        auto now = result.used;
        now.limit_s =
            std::max(0.0, options.limit_s - std::chrono::duration<double>(Clock::now() - start).count());
        auto mesh = mesher(surface, now);
        if (!mesh) return mesh.problem();
        result.mesh = std::move(mesh.value());
        skin = surface_of(result.mesh);
        pieces = piece_sizes_m(skin).size();
        ++result.tries;
    }
    result.quality = check_quality(result.mesh);
    result.change = measure_change(surface, skin);
    if (auto problem = find_strays(result.change, result.used.max_change_m, result.before.volume_doubt,
                                   result.used.size_m))
        return std::move(*problem);
    return result;
}

std::optional<Problem> find_strays(const Change& change, double max_change_m, double volume_doubt,
                                   double size_m) {
    constexpr double farthest = 10.0;    // times the allowed change
    constexpr double most_apart = 0.05;  // a thin part can lose much, although its skin hardly moves
    if (std::abs(change.volume_change) > most_apart + volume_doubt) {
        return Problem{
            "E-MESH",
            std::format("The mesh holds {:.1f} % {} volume than the shape, and at most {:.0f} % is "
                        "accepted",
                        100.0 * std::abs(change.volume_change), change.volume_change < 0.0 ? "less" : "more",
                        100.0 * most_apart),
            "Use smaller elements, and allow a smaller change"};
    }
    if (change.largest_move_m > std::max(farthest * max_change_m, size_m)) {
        return Problem{"E-MESH",
                       std::format("The skin moved by {:.3g} mm at one place, more than {:.0f} times the "
                                   "allowed {:.3g} mm",
                                   1e3 * change.largest_move_m, farthest, 1e3 * max_change_m),
                       "Look for a hole or a thin tip and repair the shape, or use smaller elements. If the "
                       "part may differ this much, allow a larger change"};
    }
    return std::nullopt;
}

std::vector<Problem> warnings_of(const MeshedShape& made) {
    std::vector<Problem> warnings;
    for (const auto& problem : made.before_problems) {
        warnings.push_back(
            {problem.code, "The shape has a fault: " + problem.text,
             "The mesher closes small holes only. Compare the mesh with the real part, or repair "
             "the shape"});
    }
    constexpr double far = 4.0;  // times the allowed change. From here on a shape should be looked at
    if (made.change.largest_move_m > far * made.used.max_change_m) {
        warnings.push_back(
            {"E-SHAPE",
             std::format("The skin moved by {:.3g} mm at one place, and {:.3g} mm is allowed",
                         1e3 * made.change.largest_move_m, 1e3 * made.used.max_change_m),
             "This happens at thin tips and closed holes. Look there, or use smaller elements"});
    }
    return warnings;
}

}  // namespace matrix::geometry
