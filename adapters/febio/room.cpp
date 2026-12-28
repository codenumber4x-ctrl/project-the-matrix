#include <unistd.h>

#include <cmath>
#include <format>

#include "adapters/febio/febio.hpp"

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

}  // namespace matrix::febio
