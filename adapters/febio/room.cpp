#include <unistd.h>

#include <cmath>
#include <format>

#include "adapters/febio/febio.hpp"
#include "adapters/febio/raw.hpp"
#include "core/geometry/import/surface.hpp"
#include "core/geometry/mesh/store.hpp"
#include "core/geometry/repair/find.hpp"

namespace matrix::febio {

namespace fs = std::filesystem;

double memory_needed_bytes(double points) {
    // A direct solver keeps the factors of its matrix. For a solid they grow with the 4/3 power of the number
    // of points. Both numbers are measured with FEBio 4.13 and Pardiso, on five meshes of a femur with 572 to
    // 8989 points.
    return 35e6 + 930.0 * std::pow(points, 4.0 / 3.0);
}

double disk_needed_bytes(double elements) {
    // All files of a run, about 350 bytes for each element of bone, and more for muscle with its fibres.
    return 150e3 + 600.0 * elements;
}

std::optional<Problem> check_room(double points, double elements, fs::path folder) {
    const double has = static_cast<double>(::sysconf(_SC_PHYS_PAGES)) * static_cast<double>(::getpagesize());
    if (const double needs = memory_needed_bytes(points); needs > has) {
        return Problem{
            "E-MEMORY",
            std::format("The solver needs about {:.3g} GB of memory, and this computer has {:.3g} GB",
                        needs / 1e9, has / 1e9),
            "Use larger elements, or a computer or cluster with more memory"};
    }
    std::error_code error;
    while (!folder.empty() && !fs::exists(folder, error) && folder != folder.parent_path()) {
        folder = folder.parent_path();  // it is made later
    }
    const auto disk = fs::space(folder.empty() ? "." : folder, error);
    if (const double needs = disk_needed_bytes(elements);
        !error && needs > static_cast<double>(disk.available)) {
        return Problem{"E-DISK",
                       std::format("A run needs about {:.3g} MB in {}, and {:.3g} MB are free", needs / 1e6,
                                   folder.string(), static_cast<double>(disk.available) / 1e6),
                       "Free space and run it again, or choose another folder"};
    }
    return std::nullopt;
}

std::optional<Problem> check_room(const validation::Study& study, const fs::path& folder) {
    if (!study.mesh_file.empty()) {
        const auto mesh = geometry::read_mesh(study.mesh_file, std::nullopt);
        if (!mesh) return mesh.problem();
        return check_room(static_cast<double>(mesh.value().points.size()),
                          static_cast<double>(mesh.value().tets.size()), folder);
    }
    const auto unit = units::parse_unit(study.units);
    if (!unit) return unit.problem();
    const auto surface = geometry::read_surface(study.shape, unit.value());
    if (!surface) return surface.problem();
    const auto shape = geometry::find_problems(surface.value());
    const double size = study.size_m > 0.0 ? study.size_m : geometry::length(shape.high - shape.low) / 20.0;
    // Counted on 12 meshes of fTetWild, of a femur, a humerus, and a biceps
    const double elements =
        3.75 * std::abs(shape.volume_m3) / std::pow(size, 3) + 9.1 * shape.area_m2 / (size * size);
    return check_room(elements / 5.0, elements, folder);
}

std::vector<validation::Mistake> check_study(const validation::Study& study, const fs::path& folder) {
    std::vector<validation::Mistake> found;
    if (!study.raw.is_null()) {
        if (const auto wrong = check_raw(study.raw))
            found.push_back({*wrong, 0, "steps[1]." + study.raw_name, true});
    }
    if (const auto wrong = check_room(study, folder)) found.push_back({*wrong, 0, "mesh", true});
    return found;
}

}  // namespace matrix::febio
