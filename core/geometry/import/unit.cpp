#include "core/geometry/import/unit.hpp"

#include <format>

#include "core/geometry/formats/text.hpp"

namespace matrix::geometry {
namespace {

constexpr std::string_view kNote = "The Matrix, lengths in ";
constexpr std::size_t kFirstLines = 4096;

}  // namespace

std::string unit_note(const units::Unit& unit) {
    return std::string(kNote) + (unit.factor == 1.0 ? "metres" : unit.text);
}

Outcome<units::Unit> check_length(const units::Unit& unit) {
    if (unit.dimension == units::kLength) return unit;
    return Problem{"E-UNIT", std::format("{} is not a length", unit.text.empty() ? "This" : unit.text),
                   "Use mm, cm, m, or inch"};
}

Outcome<units::Unit> unit_of(std::string_view data, const std::string& file,
                             const std::optional<units::Unit>& unit) {
    if (unit) {
        if (const auto length = check_length(*unit); !length) return length;
    }
    auto rest = data.substr(0, kFirstLines);
    const auto at = rest.find(kNote);
    if (at == std::string_view::npos) {
        if (unit) return *unit;
        return Problem{"E-UNIT", std::format("{} does not say its unit", file),
                       "Say whether it is in mm, cm, m, or inch"};
    }
    rest.remove_prefix(at + kNote.size());
    const std::string word(formats::next_word(rest));
    const auto stated = units::parse_unit(word == "metres" ? "m" : word);
    if (!stated || stated.value().dimension != units::kLength) {
        return formats::damaged(file, "the line with its unit was changed");
    }
    if (unit && unit->factor != stated.value().factor) {
        return Problem{"E-UNIT", std::format("{} says that it is in {}, not {}", file, word, unit->text),
                       "Leave the unit out"};
    }
    return stated;
}

}  // namespace matrix::geometry
