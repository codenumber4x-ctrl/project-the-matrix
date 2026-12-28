#pragma once

#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "core/geometry/formats/formats.hpp"
#include "core/units/quantity.hpp"

namespace matrix::geometry::formats {

/// One kind of file. An empty function means: this cannot be done.
struct Format {
    std::string ending;  ///< with its dot, in small letters
    std::string name;
    std::function<Outcome<Surface>(std::string_view, const std::string&)> read_shape;
    std::function<Outcome<RawMesh>(std::string_view, const std::string&)> read_mesh;
    std::function<std::string(const Surface&, std::string_view)> write_shape;
    std::function<std::string(const Mesh&, std::string_view)> write_mesh;
    bool keeps_unit = true;  ///< false if there is no place to say it
};

/// All formats that the core knows by itself. CAD files are read by import/cad.hpp.
const std::vector<Format>& all_formats();
const Format* find_format(const std::filesystem::path& path);

/// ".stl, .obj, .ply": the endings that can do something.
std::string endings_that(const std::function<bool(const Format&)>& can);

}  // namespace matrix::geometry::formats
