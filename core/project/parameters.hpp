#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "core/commands/command.hpp"
#include "core/units/quantity.hpp"

namespace matrix::project {

/// Works out a value or a formula. `parameters` is the field of that name in project.yaml. Parameters that
/// use each other in a circle are refused.
Outcome<units::Quantity> evaluate(const std::string& text, const Json& parameters);

struct Parameter {
    std::string name{};
    std::string text{};  ///< a value or a formula
    std::string meaning{};
};

/// Reads a table with the columns name, value, unit, and meaning. The last two may be left out.
Outcome<std::vector<Parameter>> load_table(const std::filesystem::path& path);

}  // namespace matrix::project
