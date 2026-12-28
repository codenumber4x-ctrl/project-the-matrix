#pragma once

#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace matrix::geometry::formats {

/// One element of an XML text. Its content points into the text, which must live longer.
struct Xml {
    std::string name;
    std::map<std::string, std::string, std::less<>> attributes;
    std::string_view content;  ///< the text before the first child
    std::vector<Xml> children;

    [[nodiscard]] const Xml* child(std::string_view name) const;
    [[nodiscard]] std::string attribute(std::string_view name) const;  ///< empty if it is not there
};

/// The part of XML that VTK and FEBio files use. Nothing if the text is damaged. The content of
/// <AppendedData> may be raw numbers, as VTK writes them.
std::optional<Xml> parse_xml(std::string_view text);

/// Text that is safe inside an attribute.
std::string xml_text(std::string_view text);

}  // namespace matrix::geometry::formats
