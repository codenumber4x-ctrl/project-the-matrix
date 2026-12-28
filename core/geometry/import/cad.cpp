#include "core/geometry/import/cad.hpp"

#include <format>

#include "core/geometry/formats/text.hpp"

namespace matrix::geometry {
namespace {

CadTool& tool() {
    static CadTool one;
    return one;
}

Problem no_tool(const std::filesystem::path& path) {
    return {"E-READ", std::format("{} cannot be read: CAD files need Open CASCADE", path.filename().string()),
            "Use a program that was built with it"};
}

}  // namespace

void set_cad_tool(CadTool given) { tool() = std::move(given); }

bool is_cad(const std::filesystem::path& path) {
    const auto ending = formats::ending_of(path);
    return ending == ".step" || ending == ".stp" || ending == ".iges" || ending == ".igs" ||
           ending == ".brep";
}

Outcome<Imported> read_cad(const std::filesystem::path& path, const ImportOptions& options) {
    return tool().read ? tool().read(path, options) : no_tool(path);
}

Outcome<files::Written> write_cad(const std::filesystem::path& path, const Surface& surface,
                                  const std::string& name) {
    return tool().write ? tool().write(path, surface, name) : no_tool(path);
}

}  // namespace matrix::geometry
