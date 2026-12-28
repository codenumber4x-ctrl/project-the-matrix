#pragma once

#include <functional>

#include "core/geometry/import/import.hpp"

namespace matrix::geometry {

/// STEP, IGES, and BREP need a large library, which the core does not know. An adapter puts it in here.
struct CadTool {
    std::function<Outcome<Imported>(const std::filesystem::path&, const ImportOptions&)> read;
    std::function<Outcome<files::Written>(const std::filesystem::path&, const Surface&,
                                          const std::string& name)>
        write;
};
void set_cad_tool(CadTool tool);

[[nodiscard]] bool is_cad(const std::filesystem::path& path);
Outcome<Imported> read_cad(const std::filesystem::path& path, const ImportOptions& options);
/// Each triangle becomes a flat face. A scan cannot become an exact shape.
Outcome<files::Written> write_cad(const std::filesystem::path& path, const Surface& surface,
                                  const std::string& name);

}  // namespace matrix::geometry
