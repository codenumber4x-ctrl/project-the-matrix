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

/// Reads a text Gmsh 2.2 file, and turns inside-out numbering into ours.
Outcome<Mesh> read_msh(const std::filesystem::path& path);

/// Writes a text Gmsh 2.2 file in metres, and says so in its comment. Reading it back gives the same mesh.
Outcome<files::Written> write_msh(const std::filesystem::path& path, const Mesh& mesh);

/// Like read_msh, in metres. Only files of write_msh state their unit, so others need one, else E-UNIT.
Outcome<Mesh> read_mesh(const std::filesystem::path& path, const std::optional<units::Unit>& unit);

}  // namespace matrix::geometry
