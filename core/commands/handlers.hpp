#pragma once

#include <string>

#include "core/commands/session.hpp"

namespace matrix {

/// Of a command that exists.
const Handler& handler_of(const std::string& name);

// The commands of the core, by the file in which they are.
void add_item_commands();
void add_value_commands();
void add_taking_commands();
void add_history_commands();
void add_setting_commands();

}  // namespace matrix
