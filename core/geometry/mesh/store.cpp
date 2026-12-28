#include "core/geometry/mesh/store.hpp"

#include <format>

#include "core/files/fingerprint.hpp"
#include "core/geometry/formats/formats.hpp"
#include "core/geometry/import/import.hpp"
#include "core/geometry/import/unit.hpp"

namespace matrix::geometry {
namespace {

const units::Unit kMetre{.factor = 1.0, .offset = 0.0, .dimension = units::kLength, .text = "m"};

}  // namespace

Outcome<files::Written> write_vtu(const std::filesystem::path& path, const Mesh& mesh,
                                  const std::vector<Field>& fields) {
    const auto text = formats::write_vtu(mesh, fields, unit_note(kMetre));
    if (!text) return text.problem();
    return files::write_safely(path, text.value());
}

Outcome<Mesh> read_msh(const std::filesystem::path& path) {
    const auto data = files::read_all(path);
    if (!data) return data.problem();
    const auto file = path.filename().string();
    const auto raw = formats::read_gmsh(data.value(), file);
    if (!raw) return raw.problem();
    return formats::to_mesh(raw.value(), file);
}

Outcome<files::Written> write_msh(const std::filesystem::path& path, const Mesh& mesh) {
    return files::write_safely(path, formats::write_gmsh_2(mesh, unit_note(kMetre)));
}

Outcome<Mesh> read_mesh(const std::filesystem::path& path, const std::optional<units::Unit>& unit) {
    auto imported = import_file(path, {.unit = unit});
    if (!imported) return imported.problem();
    auto& mesh = imported.value().parts.front().mesh;
    if (mesh) return std::move(*mesh);
    return Problem{"E-READ", std::format("{} holds no solid elements", path.filename().string()),
                   "Mesh the shape first"};
}

std::filesystem::path place_in_cache(const std::filesystem::path& cache, const MeshKey& key) {
    return cache / "meshes" / (files::fingerprint_of(key.shape + "\n" + key.options).substr(0, 20) + ".vtu");
}

}  // namespace matrix::geometry
