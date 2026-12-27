#pragma once

#include <catch2/catch_test_macros.hpp>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>

#include "core/geometry/import/surface.hpp"

namespace matrix::tests {

/// The folder with the downloaded shapes. Without it the test fails, so a missing download is noticed.
inline std::filesystem::path anatomy_folder() {
    const char* set = std::getenv("MATRIX_ANATOMY");
    const auto folder = set != nullptr && *set != '\0'
                            ? std::filesystem::path(set)
                            : std::filesystem::path(MATRIX_SOURCE_FOLDER) / ".anatomy";
    if (!std::filesystem::exists(folder / "bodyparts3d" / "obj" / "FJ3365.obj")) {
        FAIL("No anatomy in " << folder.string() << ". Run: bash packaging/anatomy/fetch_bodyparts3d.sh");
    }
    return folder;
}

/// The file of one BodyParts3D shape, for example FJ3365 for the right femur.
inline std::filesystem::path body_part_file(const std::string& id) {
    return anatomy_folder() / "bodyparts3d" / "obj" / (id + ".obj");
}

/// One BodyParts3D shape, in metres.
inline geometry::Surface body_part(const std::string& id) {
    const auto unit = units::parse_unit("mm");
    REQUIRE(unit.ok());
    auto surface = geometry::read_surface(body_part_file(id), unit.value());
    if (!surface) FAIL(surface.problem().text);
    return std::move(surface.value());
}

/// What the makers of the scan wrote at the top of the file. It checks our own reading.
struct Stated {
    std::string name;
    geometry::Point low_mm{}, high_mm{};
    double volume_cm3 = 0.0;
};

inline Stated stated_by_makers(const std::string& id) {
    std::ifstream file(body_part_file(id));
    Stated facts;
    int found = 0;
    for (std::string line; std::getline(file, line) && line.starts_with('#');) {
        const auto text = line.substr(line.find(": ") + 1);
        if (line.starts_with("# English name")) facts.name = text.substr(1);
        if (line.starts_with("# Volume(cm3)")) facts.volume_cm3 = std::stod(text), ++found;
        if (line.starts_with("# Bounds(mm)")) {
            auto& l = facts.low_mm;
            auto& h = facts.high_mm;
            found += std::sscanf(text.c_str(), " (%lf,%lf,%lf)-(%lf,%lf,%lf)", &l[0], &l[1], &l[2], &h[0],
                                 &h[1], &h[2]);
        }
    }
    if (found != 7) FAIL("The first lines of " << id << ".obj do not state its size and volume");
    return facts;
}

}  // namespace matrix::tests
