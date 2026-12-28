#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "core/commands/command.hpp"
#include "core/errors/outcome.hpp"

namespace matrix::yaml {

/// The way to one value: names of fields, places in a list such as [1], and entries by their id such as
/// [press].
using Path = std::vector<std::string>;

/// Reads steps[1].conditions[2].value
Outcome<Path> parse_path(std::string_view text);

/// Reads YAML into plain data. A mistake is E-CONFIG, and names the line. `name` is the file, for the
/// message.
Outcome<Json> read(const std::string& text, const std::string& name);

/// What a word without quotes means: a number, yes or no, nothing, or text.
Json meaning_of(const std::string& word);

/// Readable text, one field per line. Each line starts with `indent` spaces.
std::string write(const Json& value, int indent = 0);

/// The same on one line, as in {kind: load, value: 20 N}.
std::string write_short(const Json& value);

std::string to_text(const Path& path);

/// Null if there is nothing at this place.
[[nodiscard]] const Json* find(const Json& root, const Path& path);

/// Changes the data itself, or removes a value when `value` is null. False if there is no such place.
bool put(Json& root, const Path& path, const Json* value);

/// Changes only the text of this one value, so that comments and layout stay. Adds the field if it is new.
/// The entry after the last one of a list adds to the list.
Outcome<std::string> set(const std::string& text, const Path& path, const Json& value);
Outcome<std::string> remove(const std::string& text, const Path& path);

/// Where the entries of a list at the top of the file are, counted in bytes. Every place is the start of a
/// line.
struct ListPlace {
    std::size_t field = 0;             ///< the line with the name of the list
    std::size_t end = 0;               ///< after its last line
    std::vector<std::size_t> entries;  ///< empty if the list is written on one line
};
ListPlace find_list(const std::string& text, const std::string& field);

}  // namespace matrix::yaml
