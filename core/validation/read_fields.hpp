#pragma once

#include "core/validation/block.hpp"

namespace matrix::validation {

/// The one block of fields that a settings file holds. E-CONFIG with the line if it is no such file.
Outcome<YAML::Node> read_fields(const std::string& text, const std::string& name);

/// The first mistake that stops, with its file, line, and field. Nothing if there is none.
std::optional<Problem> first_mistake(const std::vector<Mistake>& found, const std::string& name);

}  // namespace matrix::validation
