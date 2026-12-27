#include "core/geometry/single_file.hpp"

#include <algorithm>
#include <format>

#include "core/geometry/import/surface.hpp"

namespace matrix::geometry {
namespace {

namespace fs = std::filesystem;

std::string ending_of(const fs::path& path) {
    auto ending = path.extension().string();
    for (char& c : ending) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return ending;
}

Outcome<files::Written> write_mesh(const fs::path& target, const Mesh& mesh) {
    return ending_of(target) == ".vtu" ? write_vtu(target, mesh, {}) : write_msh(target, mesh);
}

}  // namespace

std::vector<Problem> problems_of(const SurfaceReport& report) {
    std::vector<Problem> problems;
    const auto add = [&](std::size_t count, std::string_view what, std::string fix) {
        if (count > 0) problems.push_back({"E-SHAPE", std::format("{} {}", count, what), std::move(fix)});
    };
    add(report.open_edges, "open edges, so the skin has holes", "Mesh it, which closes small holes");
    add(report.crowded_edges, "edges belong to more than two triangles", "Mesh it, which rebuilds the skin");
    add(report.flipped_edges, "edges join triangles that face opposite ways",
        "Turn the wrong triangles over");
    add(report.flat_triangles, "triangles have no area", "Remove them, or mesh the shape");
    if (report.closed() && report.volume_m3 < 0.0) {
        problems.push_back({"E-SHAPE", "The skin is inside out", "Turn all triangles over"});
    }
    return problems;
}

Outcome<FileCheck> check_file(const fs::path& source, const std::optional<units::Unit>& unit) {
    FileCheck check;
    Surface skin;
    if (ending_of(source) == ".msh") {
        const auto mesh = read_mesh(source, unit);
        if (!mesh) return mesh.problem();
        check.is_mesh = true;
        check.elements = mesh.value().tets.size();
        check.quality = check_quality(mesh.value());
        skin = surface_of(mesh.value());
    } else {
        auto surface = read_surface(source, unit);
        if (!surface) return surface.problem();
        skin = std::move(surface.value());
    }
    check.points = skin.points.size();
    check.triangles = skin.triangles.size();
    check.surface = find_problems(skin);
    check.problems = problems_of(check.surface);
    if (const auto& bad = check.quality.inverted; !bad.empty()) {
        check.problems.push_back(
            {"E-MESH",
             std::format("{} elements are inside out, the first is number {}", bad.size(), bad[0] + 1),
             "Mesh again, or use another mesher"});
    }
    return check;
}

Outcome<MeshedFile> mesh_file(const fs::path& source, const fs::path& target,
                              const std::optional<units::Unit>& unit, MeshOptions options,
                              const Mesher& mesher) {
    // Everything that can be known now is checked now, not after minutes of meshing.
    if (const auto ending = ending_of(target); ending != ".msh" && ending != ".vtu") {
        return Problem{"E-EXPORT", std::format("A mesh cannot be written as \"{}\" yet", ending),
                       "Use .msh for Gmsh, or .vtu for ParaView"};
    }
    std::error_code ignored;
    if (fs::equivalent(source, target, ignored)) {
        return Problem{"E-INPUT", "The mesh would replace the original shape", "Give another name"};
    }
    if (const auto folder = fs::absolute(target).parent_path(); !fs::is_directory(folder, ignored)) {
        return Problem{"E-INPUT", std::format("The folder {} does not exist", folder.string()),
                       "Create it, or choose another"};
    }
    const auto surface = read_surface(source, unit);
    if (!surface) return surface.problem();

    MeshedFile result;
    result.before = find_problems(surface.value());
    result.before_problems = problems_of(result.before);
    const double diagonal = length(result.before.high - result.before.low);
    result.used = options;
    if (options.size_m == 0.0) result.used.size_m = diagonal / 20.0;
    if (options.max_change_m == 0.0) result.used.max_change_m = diagonal / 1000.0;

    const auto wanted = static_cast<std::size_t>(std::max<std::ptrdiff_t>(
        1, std::ranges::count_if(piece_sizes_m(surface.value()),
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
        auto mesh = mesher(surface.value(), result.used);
        if (!mesh) return mesh.problem();
        result.mesh = std::move(mesh.value());
        skin = surface_of(result.mesh);
        pieces = piece_sizes_m(skin).size();
        ++result.tries;
    }
    result.quality = check_quality(result.mesh);
    result.change = measure_change(surface.value(), skin);
    if (const auto written = write_mesh(target, result.mesh); !written) return written.problem();
    return result;
}

}  // namespace matrix::geometry
