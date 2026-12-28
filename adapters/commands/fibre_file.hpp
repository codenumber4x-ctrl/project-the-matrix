#pragma once

#include <string>

#include "core/errors/outcome.hpp"
#include "core/geometry/shapes.hpp"

namespace matrix::commands {

struct FibreFile {
    std::string vtu;  ///< the mesh with one direction for each element, called "fibres"
    std::size_t elements = 0;
    double mean_angle_rad = 0.0;  ///< to the long axis of the muscle
    double largest_angle_rad = 0.0;
};

/// Fibres from one end to the other. An end is the name of a region of the mesh, or two shares of its length
/// from its low to its high end, such as 0:0.25.
Outcome<FibreFile> fibre_file(const geometry::Mesh& mesh, const std::string& start, const std::string& end);

}  // namespace matrix::commands
