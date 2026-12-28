#include "core/manager/shapes.hpp"

#include <cstdlib>

namespace matrix::manager {

namespace fs = std::filesystem;

const std::vector<ShapeSet>& shape_sets() {
    static const std::vector<ShapeSet> sets{
        {"bodyparts3d", "real bones and muscles, for the examples",
         "bash packaging/anatomy/fetch_bodyparts3d.sh"},
        {"z-anatomy", "our stand-in body", "bash packaging/anatomy/fetch_z_anatomy.sh"}};
    return sets;
}

fs::path anatomy_folder() {
    if (const char* chosen = std::getenv("MATRIX_ANATOMY"); chosen != nullptr && *chosen != '\0') {
        return fs::absolute(chosen);
    }
    const auto here = fs::current_path();
    for (auto up = here;; up = up.parent_path()) {
        if (fs::is_directory(up / ".anatomy")) return up / ".anatomy";
        if (up == up.parent_path()) return here / ".anatomy";
    }
}

}  // namespace matrix::manager
