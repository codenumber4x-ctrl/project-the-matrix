#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "core/files/atomic_write.hpp"
#include "core/geometry/shapes.hpp"
#include "core/units/quantity.hpp"

namespace matrix::geometry {

struct ImportOptions {
    std::optional<units::Unit> unit{};  ///< for files that do not say it
    double fineness_m = 0.0;  ///< CAD: how far triangles may be from the true face. 0: 1/2000 of the size
};

/// One body of a file, in metres.
struct ImportedPart {
    std::string name;            ///< empty if the file has none
    Surface surface;             ///< its skin
    std::optional<Mesh> mesh{};  ///< if it is filled with elements
};

struct Imported {
    std::string format;  ///< such as STEP
    std::string unit;    ///< in which the file was written
    std::vector<ImportedPart> parts;
    std::vector<Problem> warnings;  ///< what the file holds and we leave out
};

/// Reads any shape or mesh. The ending of the name chooses the reader.
Outcome<Imported> import_file(const std::filesystem::path& path, const ImportOptions& options);

/// All bodies of a file as one skin.
Surface joined(const Imported& imported);

}  // namespace matrix::geometry
