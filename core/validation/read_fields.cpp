#include "core/validation/read_fields.hpp"

#include <algorithm>
#include <format>

namespace matrix::validation {

Outcome<YAML::Node> read_fields(const std::string& text, const std::string& name) {
    try {
        const auto documents = YAML::LoadAll(text);
        if (documents.size() == 1 && documents[0].IsMap()) return documents[0];
        return Problem{"E-CONFIG", std::format("{} does not hold one block of fields", name),
                       "Make a new one, and copy its layout"};
    } catch (const YAML::Exception& error) {
        return Problem{"E-CONFIG",
                       std::format("{}, line {}: {}", name, std::max(1, error.mark.line + 1), error.msg),
                       "Correct it"};
    }
}

std::optional<Problem> first_mistake(const std::vector<Mistake>& found, const std::string& name) {
    const auto first = std::ranges::find_if(found, &Mistake::stops);
    if (first == found.end()) return std::nullopt;
    return Problem{first->code,
                   std::format("{}, line {}, {}: {}", name, first->line, first->field, first->text),
                   first->fix};
}

}  // namespace matrix::validation
