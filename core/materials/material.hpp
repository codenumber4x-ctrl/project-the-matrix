#pragma once

#include <string>
#include <vector>

#include "core/commands/command.hpp"

namespace matrix::materials {

/// Names in the library that comes with the program.
std::vector<std::string> library_names();
/// The file of a library material, as text. E-NOTFOUND if there is none of this name.
Outcome<std::string> library_text(const std::string& name);

/// Values that a material still needs for this kind of physics, such as thermal.conductivity.
std::vector<std::string> missing_for(const Json& material, const std::string& physics);

/// Units of the values we know, and a source for each. `parameters` are those of the project.
std::vector<Problem> check_material(const Json& material, const Json& parameters);

}  // namespace matrix::materials
