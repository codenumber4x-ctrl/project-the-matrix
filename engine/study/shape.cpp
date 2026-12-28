#include "engine/study/shape.hpp"

#include "core/geometry/import/surface.hpp"

namespace matrix::engine {

Outcome<geometry::Surface> read_shape(const validation::Study& study) {
    const auto unit = units::parse_unit(study.units);
    if (!unit) return unit.problem();
    return geometry::read_surface(study.shape, unit.value());
}

std::vector<validation::Mistake> shape_warnings(const std::vector<Problem>& problems) {
    std::vector<validation::Mistake> warnings;
    for (const auto& one : problems) {
        warnings.push_back({{one.code, "The shape has a fault: " + one.text,
                             "The mesher closes small holes only. Compare the mesh with the real part, "
                             "or repair the shape"},
                            0,
                            "part.file",
                            false});
    }
    return warnings;
}

std::vector<std::filesystem::path> shapes_of(const validation::Study& study) {
    std::vector<std::filesystem::path> all;
    if (!study.shape.empty()) all.push_back(study.shape);
    if (!study.setup) return all;
    for (const auto& part : study.setup->parts) {
        if (!part.shape.empty()) all.push_back(part.shape);
    }
    return all;
}

std::vector<std::filesystem::path> meshes_of(const validation::Study& study) {
    std::vector<std::filesystem::path> all;
    if (!study.mesh_file.empty()) all.push_back(study.mesh_file);
    if (!study.setup) return all;
    for (const auto& part : study.setup->parts) {
        if (!part.mesh_file.empty()) all.push_back(part.mesh_file);
    }
    return all;
}

}  // namespace matrix::engine
