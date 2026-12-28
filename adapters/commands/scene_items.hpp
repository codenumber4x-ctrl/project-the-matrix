#pragma once

#include "core/commands/session.hpp"

/// What cameras for pictures and rooms for sound share: a text file of the project with an item, and results
/// that belong to it.
namespace matrix::commands {

/// Adds a text file FOLDER/NAME.yaml with an item of this kind.
Outcome<Item> add_text_item(Session& session, const std::string& kind, const std::string& folder,
                            const std::string& name, const std::string& text);
/// The only one of this kind if the name is empty.
Outcome<Item> choose_item(const Session& session, const std::string& kind, const std::string& name);
/// A new item for results of `parent`, with its empty folder runs/KIND-N.
Outcome<Item> new_result(Session& session, const std::string& kind, const Item& parent);
/// Parts by name or ID, or all parts that are not suppressed.
Outcome<std::vector<Item>> parts_named(const Session& session, const std::vector<std::string>& names);
/// Cores that were asked for, or as many as the computer has.
int cores_in(const Json& inputs);

}  // namespace matrix::commands
