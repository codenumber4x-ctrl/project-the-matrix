#pragma once

#include <optional>
#include <string>

#include "adapters/contract/adapter.hpp"

namespace matrix::febio {

/// Puts parts that a study writes in FEBio's own words into the text of a .feb file, so that every feature of
/// FEBio can be used. `raw` has the sections of a .feb file, as in:
///
///   Control: {time_steps: 20, solver: {type: solid, dtol: 1e-6}}
///   Loads:
///     body_load: {type: const, z: 9.8}
///
/// Words such as type, id, name, and lc become attributes, a list of numbers becomes one value, and any other
/// list becomes several elements. A number with attributes is written as {lc: 1, value: 5}. An element with
/// an id or name that is already there changes that one, and so does everything in Control. The rest is
/// added. Every name is checked against `catalogue` first: E-NOTFOUND says which name was probably meant.
Outcome<std::string> add_raw(const std::string& feb, const Json& raw, const adapters::Catalogue& catalogue);

/// The same check of names, before there is a model.
std::optional<Problem> check_raw(const Json& raw);

/// Gives each feature of the file the changed settings that the project keeps for it. `settings` has names
/// such as solver/solid.dtol.
Outcome<std::string> add_settings(const std::string& feb, const Json& settings,
                                  const adapters::Catalogue& catalogue);

}  // namespace matrix::febio
