#pragma once

#include <QTest>
#include <QtGlobal>
#include <array>
#include <cstdlib>
#include <filesystem>
#include <string>

#include "core/commands/session.hpp"
#include "core/geometry/import/surface.hpp"
#include "core/geometry/mesh/store.hpp"

namespace matrix::tests {

/// One BodyParts3D file. The shapes are downloaded, not stored.
inline std::filesystem::path body_part_file(const std::string& id) {
    const char* set = std::getenv("MATRIX_ANATOMY");
    const auto folder =
        set ? std::filesystem::path(set) : std::filesystem::path(MATRIX_SOURCE_FOLDER) / ".anatomy";
    const auto file = folder / "bodyparts3d" / "obj" / (id + ".obj");
    if (!std::filesystem::exists(file)) {
        qFatal("No anatomy. Run: bash packaging/anatomy/fetch_bodyparts3d.sh");
    }
    return file;
}

/// Makes a result file from a muscle: every triangle of its skin and one point inside form an element. The
/// movement and stress are known, so that what the window says about them can be checked.
inline void write_result(const std::filesystem::path& file) {
    const auto unit = units::parse_unit("mm");
    const auto skin = geometry::read_surface(body_part_file("FJ1478"), unit.value());
    if (!skin) qFatal("%s", skin.problem().text.c_str());
    geometry::Mesh mesh;
    mesh.points = skin.value().points;
    geometry::Point middle{};
    for (const auto& point : mesh.points)
        middle = middle + (1.0 / static_cast<double>(mesh.points.size())) * point;
    mesh.points.push_back(middle);
    const auto last = static_cast<std::int32_t>(mesh.points.size()) - 1;
    for (const auto& t : skin.value().triangles) mesh.tets.push_back({t[0], t[1], t[2], last});
    geometry::Field movement{"movement (m)", true, 3, {}};
    for (std::size_t i = 0; i < mesh.points.size(); ++i) {
        const double share = static_cast<double>(i) / static_cast<double>(mesh.points.size() - 1);
        movement.values.insert(movement.values.end(), {0.003 * share, 0.0, 0.004 * share});  // at most 5 mm
    }
    geometry::Field stress{"stress (Pa)", false, 6, {}};
    geometry::Field sum{"von Mises stress (Pa)", false, 1, {}};
    for (std::size_t i = 0; i < mesh.tets.size(); ++i) {
        const double share = static_cast<double>(i) / static_cast<double>(mesh.tets.size() - 1);
        stress.values.insert(stress.values.end(), {-250e3 * share, 0, 0, 10e3, 0, 0});
        sum.values.push_back(200e3 * share);  // at most 200 kPa
    }
    if (const auto written = geometry::write_vtu(file, mesh, {movement, stress, sum}); !written) {
        qFatal("%s", written.problem().text.c_str());
    }
}

/// Actions for tests: they add items as they are told, take time, or fail in a chosen way.
void add_test_commands();

}  // namespace matrix::tests
