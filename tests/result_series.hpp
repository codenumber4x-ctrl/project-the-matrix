#pragma once

#include <format>

#include "core/geometry/mesh/store.hpp"
#include "tests/anatomy.hpp"
#include "tests/project_of_test.hpp"

namespace matrix::tests {

/// Six moments of a thigh bone that moves along x, by 5 mm at the end. They stand for any solver.
inline void write_series(const std::filesystem::path& folder) {
    geometry::Mesh mesh;
    const auto skin = body_part("FJ3365");
    mesh.points = skin.points;
    geometry::Point middle{};
    for (const auto& point : mesh.points)
        middle = middle + (1.0 / static_cast<double>(mesh.points.size())) * point;
    mesh.points.push_back(middle);
    const auto last = static_cast<std::int32_t>(mesh.points.size()) - 1;
    for (const auto& t : skin.triangles) mesh.tets.push_back({t[0], t[1], t[2], last});
    std::filesystem::create_directories(folder);
    std::string list = "<VTKFile type=\"Collection\" version=\"0.1\"><Collection>\n";
    for (int step = 0; step <= 5; ++step) {
        geometry::Field movement{"movement (m)", true, 3, {}};
        for (std::size_t i = 0; i < mesh.points.size(); ++i) {
            movement.values.insert(movement.values.end(), {0.001 * step, 0.0, 0.0});
        }
        const auto name = std::format("result-{}.vtu", step);
        REQUIRE(geometry::write_vtu(folder / name, mesh, {movement}).ok());
        list += std::format("<DataSet timestep=\"{}\" file=\"{}\"/>\n", 0.1 * step, name);
    }
    REQUIRE(files::write_safely(folder / "result.pvd", list + "</Collection></VTKFile>\n").ok());
}

/// A finished run of the part "femur" in the project, as run-1.
inline void add_moving_run(ProjectOfTest& project) {
    project.run("NewStudy", {{"name", "walk"}, {"part", "femur"}});
    write_series(project.folder() / "runs/run-1");
    project.put({{"id", "run-1"},
                 {"kind", "run"},
                 {"name", "walk 1"},
                 {"parent", project.item("walk").id},
                 {"file", "runs/run-1"},
                 {"state", "ok"}});
}

}  // namespace matrix::tests
