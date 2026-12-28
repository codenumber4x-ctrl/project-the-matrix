#include "core/geometry/import/surface.hpp"

#include "core/geometry/formats/formats.hpp"
#include "core/geometry/import/import.hpp"

namespace matrix::geometry {

Outcome<Surface> read_surface(const std::filesystem::path& path, const std::optional<units::Unit>& unit) {
    auto imported = import_file(path, {.unit = unit});
    if (!imported) return imported.problem();
    auto& parts = imported.value().parts;
    return parts.size() == 1 ? std::move(parts.front().surface) : joined(imported.value());
}

Outcome<files::Written> write_surface(const std::filesystem::path& path, const Surface& surface) {
    return files::write_safely(path, formats::write_stl(surface));
}

}  // namespace matrix::geometry
