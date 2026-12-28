#pragma once

#include <filesystem>
#include <string>
#include <vector>

/// The real shapes that the examples use. They are downloaded, never stored with the program.
namespace matrix::manager {

struct ShapeSet {
    std::string name;
    std::string does;
    std::string get;  ///< the command that gets it
};
const std::vector<ShapeSet>& shape_sets();

/// $MATRIX_ANATOMY, or .anatomy in the current folder or one above it.
std::filesystem::path anatomy_folder();

}  // namespace matrix::manager
