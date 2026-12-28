#pragma once

#include <map>
#include <string>
#include <string_view>
#include <vector>

#include "core/errors/outcome.hpp"

namespace matrix::febio {

/// One element of a .feb file, in a form that can be changed.
struct Element {
    std::string tag;
    std::map<std::string, std::string, std::less<>> attributes;
    std::string text;
    std::vector<Element> children;

    [[nodiscard]] std::string attribute(std::string_view name) const;  ///< empty if it is not there
};

/// Reads the part of XML that write_feb uses: no comments, and text or children in an element, not both.
Outcome<Element> read_element(std::string_view text);
std::string write_element(const Element& element);

}  // namespace matrix::febio
