#pragma once

#include <string>
#include <vector>

#include "adapters/contract/adapter.hpp"
#include "adapters/febio/xml.hpp"

/// How one section of a .feb file looks, for raw.cpp.
namespace matrix::febio {

/// In the order in which FEBio wants to read them
const std::vector<std::string>& section_names();
/// Whether it holds no features, so that only FEBio itself can check it
bool is_free(const std::string& section);
/// Which kind of feature an element holds, or empty. Several features have the same name in different kinds.
std::string kind_of(const std::string& tag);
/// A number, a flag, a text, or a list of numbers, as FEBio reads it
std::string word(const Json& value);

/// `module` is the type of the model, such as solid. Its controls have the same name.
Outcome<Element> build_section(const std::string& name, const Json& value, const std::string& module,
                               const adapters::Catalogue& catalogue);

}  // namespace matrix::febio
