#pragma once

#include <filesystem>
#include <optional>
#include <string>

#include "core/files/atomic_write.hpp"
#include "core/geometry/shapes.hpp"
#include "core/units/quantity.hpp"

namespace matrix::geometry {

/// Values on points or elements, with 1 or more numbers each.
struct Field {
    std::string name;  ///< with its unit, such as "stress (Pa)"
    bool on_points = true;
    std::size_t width = 1;
    std::vector<double> values;
};

/// Writes a .vtu file, which ParaView opens.
Outcome<files::Written> write_vtu(const std::filesystem::path& path, const Mesh& mesh,
                                  const std::vector<Field>& fields);

/// Reads a text Gmsh file in its own unit, and turns inside-out numbering into ours.
Outcome<Mesh> read_msh(const std::filesystem::path& path);

/// Writes a text Gmsh 2.2 file in metres, and says so in its comment. Reading it back gives the same mesh.
Outcome<files::Written> write_msh(const std::filesystem::path& path, const Mesh& mesh);

/// Reads the solid elements of any mesh file that import_file can read, in metres. Our own files state their
/// unit, others need one, else E-UNIT.
Outcome<Mesh> read_mesh(const std::filesystem::path& path, const std::optional<units::Unit>& unit);

/// How a mesh was made: it is the same mesh as long as this text is the same.
struct MeshKey {
    std::string shape;    ///< fingerprint of the file with the shape
    std::string options;  ///< all settings of the mesher, in a fixed order
};
/// Where the cache keeps this mesh. Some meshers give another mesh each time, so a stored one is used again.
std::filesystem::path place_in_cache(const std::filesystem::path& cache, const MeshKey& key);

}  // namespace matrix::geometry
