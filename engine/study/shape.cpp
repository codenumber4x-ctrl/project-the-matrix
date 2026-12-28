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

}  // namespace matrix::engine
