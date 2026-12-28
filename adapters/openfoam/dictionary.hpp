#pragma once

#include <string>
#include <string_view>

#include "core/commands/command.hpp"

/// The language of OpenFOAM's settings files. A block becomes an object, and any other value stays the text
/// that OpenFOAM reads, such as "Gauss linear".
namespace matrix::openfoam {

/// One entry on each line, without the head of a file. An entry that is null is left out.
std::string write_entries(const Json& entries, int depth = 0);

/// A whole file with its head. `kind` is OpenFOAM's own word, such as dictionary or volVectorField.
std::string write_file(const std::string& name, const std::string& kind, const Json& entries);

/// E-READ says in which line. A line that starts with # keeps that word as the name of its entry.
Outcome<Json> read_entries(std::string_view text, const std::string& file);

/// Lays `changes` over `entries`, block by block. Null takes an entry away.
void lay_over(Json& entries, const Json& changes);

}  // namespace matrix::openfoam
