#pragma once

#include <functional>
#include <string>

#include "core/commands/command.hpp"
#include "core/project/project.hpp"

namespace matrix {

/// What the checks need to know about the open project.
struct InputContext {
    std::function<Outcome<Item>(const std::string&)> find{};
    Json parameters = Json::object();  ///< for formulas
};

/// Checks one value, and gives it in its proper form: "5" becomes 5 for a whole number, a path becomes
/// absolute, and an item becomes its ID. `project` is null when none is open. Then items are not looked up.
Outcome<Json> check_kind(const InputInfo& input, const Json& value, const InputContext* project);

/// Checks all inputs of a command: missing, unknown, and wrong ones. The result has only those that were
/// given.
Outcome<Json> check_inputs(const CommandInfo& command, const Json& inputs, const InputContext* project);

/// Adds the standard values of inputs that were left out. Without a standard value they stay away.
Json with_standards(const CommandInfo& command, Json inputs);

}  // namespace matrix
