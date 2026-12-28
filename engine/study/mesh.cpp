#include "engine/study/mesh.hpp"

#include <chrono>
#include <format>

#include "core/geometry/import/surface.hpp"
#include "core/geometry/mesh/store.hpp"
#include "core/geometry/single_file.hpp"
#include "engine/study/shape.hpp"

namespace fs = std::filesystem;

namespace matrix::engine {
namespace {

constexpr const char* kFile = "mesh.msh";

Json facts_of(const geometry::Mesh& mesh, const geometry::Quality& quality, const geometry::Change& change) {
    return {{"file", kFile},
            {"points", mesh.points.size()},
            {"elements", mesh.tets.size()},
            {"inverted", quality.inverted.size()},
            {"worst_shape", quality.worst_shape},
            {"worst_element", quality.worst + 1},
            {"volume_m3", quality.volume_m3},
            {"volume_change", change.volume_change},
            {"largest_move_m", change.largest_move_m}};
}

std::vector<validation::Mistake> as_warnings(const std::vector<Problem>& problems) {
    std::vector<validation::Mistake> warnings;
    for (const auto& one : problems) warnings.push_back({one, 0, "", false});
    return warnings;
}

Outcome<RunMesh> make_new(validation::Study& study, const fs::path& folder, const Tell& tell,
                          const std::atomic<bool>& stop) {
    using Clock = std::chrono::steady_clock;
    const auto mesher = geometry::find_mesher(study.mesher);
    if (!mesher) return mesher.problem();
    tell("mesh", -1.0, std::format("Meshing {} with {}", study.part, mesher.value().label));
    const auto unit = units::parse_unit(study.units);
    if (!unit) return unit.problem();
    const auto start = Clock::now();
    auto made = geometry::mesh_file(study.shape, folder / kFile, unit.value(),
                                    {.size_m = study.size_m,
                                     .max_change_m = study.max_change_m,
                                     .cores = study.cores,
                                     .limit_s = study.time_s,
                                     .own = study.mesher_own,
                                     .stop = &stop},
                                    mesher.value().mesh);
    if (!made) return made.problem();
    auto& found = made.value();
    study.size_m = found.used.size_m;
    study.max_change_m = found.used.max_change_m;
    auto facts = facts_of(found.mesh, found.quality, found.change);
    facts["size_m"] = found.used.size_m;
    facts["max_change_m"] = found.used.max_change_m;
    facts["tries"] = found.tries;
    auto warnings = as_warnings(geometry::warnings_of(found));
    return RunMesh{std::move(found.mesh), std::move(facts),
                   std::chrono::duration<double>(Clock::now() - start).count(), std::move(warnings)};
}

Outcome<RunMesh> read_finished(const validation::Study& study, const fs::path& folder) {
    auto mesh = geometry::read_mesh(study.mesh_file, std::nullopt);
    if (!mesh) return mesh.problem();
    const auto shape = read_shape(study);
    if (!shape) return shape.problem();
    const auto change = geometry::measure_change(shape.value(), geometry::surface_of(mesh.value()));
    if (change.largest_move_m > 0.1 * geometry::longest_side(shape.value().points)) {
        return Problem{
            "E-INPUT",
            std::format("{} is not a mesh of {}", study.mesh_file.string(), study.shape.filename().string()),
            "Give the mesh of this shape"};
    }
    if (const auto written = geometry::write_msh(folder / kFile, mesh.value()); !written) {
        return written.problem();
    }
    auto facts = facts_of(mesh.value(), geometry::check_quality(mesh.value()), change);
    return RunMesh{std::move(mesh.value()), std::move(facts), std::nullopt,
                   shape_warnings(geometry::problems_of(geometry::find_problems(shape.value())))};
}

}  // namespace

Outcome<RunMesh> get_mesh(validation::Study& study, const fs::path& folder, const Tell& tell,
                          const std::atomic<bool>& stop) {
    if (study.mesh_file.empty()) {
        return make_new(study, folder, tell, stop);
    }
    tell("mesh", -1.0, std::format("Reading the mesh {}", study.mesh_file.string()));
    return read_finished(study, folder);
}

}  // namespace matrix::engine
