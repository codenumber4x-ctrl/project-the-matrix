#include <algorithm>
#include <map>
#include <set>

#include "core/geometry/formats/formats.hpp"
#include "core/geometry/formats/text.hpp"

namespace matrix::geometry::formats {
namespace {

/// Before a comment that gives a number its name, as we write it.
constexpr std::string_view kNamed = "$ Region ";

/// Reads 1.5E-3, and also Nastran's own short form 1.5-3.
bool read_real(std::string_view word, double& number) {
    std::string text(word);
    for (char& c : text) c = c == 'd' || c == 'D' ? 'E' : c;
    const auto sign = text.find_last_of("+-");
    if (sign != std::string::npos && sign > 0 && std::tolower(text[sign - 1]) != 'e') text.insert(sign, "E");
    return read_number(text, number);
}

/// A row of the file: its name, and its values without gaps in their order.
struct Card {
    std::string name;
    std::vector<std::string> fields;
};

class Reader {
  public:
    Reader(std::string_view data, const std::string& file) : rest_(data), file_(file) {}

    Outcome<RawMesh> read() {
        std::optional<Card> card;
        while (auto line = next_line(rest_)) {
            if (line->starts_with(kNamed)) {
                name(line->substr(kNamed.size()));
                continue;
            }
            const auto text = line->substr(0, line->find('$'));
            if (trim(text).empty()) continue;
            if (const auto word = lower(trim(text)); word.starts_with("enddata")) {
                complete_ = true;
                break;
            } else if (word.starts_with("set ")) {
                if (!set(text)) return damaged(file_, std::format("the line \"{}\" is damaged", text));
                continue;
            } else if (word.starts_with("include")) {
                return Problem{"E-READ", std::format("{} takes lines from another file", file_),
                               "Write everything to one file"};
            }
            if (goes_on(text)) {
                if (card) add_fields(*card, text);
                continue;
            }
            if (card && !use(*card)) return damaged(file_, std::format("a {} row is damaged", card->name));
            card = Card{};
            add_fields(*card, text);
        }
        if (card && !use(*card)) return damaged(file_, std::format("a {} row is damaged", card->name));
        if (own_axes_) {
            return Problem{"E-READ", std::format("{} gives points in axes of its own", file_),
                           "Write all points in the basic axes"};
        }
        if (!complete_ && !mesh_.nodes.empty()) return damaged(file_, "its last line, ENDDATA, is missing");
        add_groups();
        return std::move(mesh_);
    }

  private:
    static bool goes_on(std::string_view line) {
        return line.front() == '+' || line.front() == '*' || line.front() == ',' ||
               line.starts_with("        ");
    }

    /// Rows are 8 wide, 16 wide with a star after the name, or parted by commas.
    static void add_fields(Card& card, std::string_view line) {
        const bool first = card.name.empty();
        if (const auto comma = line.find(','); comma != std::string_view::npos) {
            std::size_t place = 0;
            while (true) {
                const auto end = std::min(line.find(','), line.size());
                const auto field = trim(line.substr(0, end));
                if (place == 0 && first) {
                    card.name = lower(field.substr(0, field.find('*')));
                } else if (place > 0 && place < 9) {
                    card.fields.emplace_back(field);
                }
                ++place;
                if (end == line.size()) return;
                line.remove_prefix(end + 1);
            }
        }
        const auto head = trim(line.substr(0, 8));
        const std::size_t width = head.find('*') == std::string_view::npos ? 8 : 16;
        if (first) card.name = lower(head.substr(0, head.find('*')));
        for (std::size_t at = 8; at < std::min<std::size_t>(line.size(), 72); at += width) {
            card.fields.emplace_back(trim(line.substr(at, std::min(width, 72 - at))));
        }
    }

    bool use(Card& card) {
        while (!card.fields.empty() && card.fields.back().empty()) card.fields.pop_back();
        const auto& f = card.fields;
        const auto number = [&](std::size_t i, Number& value) {
            return i < f.size() && read_number(std::string_view(f[i]), value);
        };
        if (card.name == "grid") {
            RawMesh::Node node{};
            if (f.size() < 5 || !number(0, node.number)) return false;
            own_axes_ = own_axes_ || (!f[1].empty() && f[1] != "0");
            for (std::size_t x = 0; x < 3; ++x) {
                if (!read_real(f[x + 2], node.place[x])) return false;
            }
            mesh_.nodes.push_back(node);
            return true;
        }
        if (card.name == "ctetra" || card.name == "ctria3") {
            const std::size_t corners = card.name == "ctetra" ? 4 : 3;
            Number id = 0, group = 0;
            if (!number(0, id) || !number(1, group)) return false;
            if (corners == 4 && f.size() > 6) {
                ++mesh_.unusable["CTETRA with middle points"];
                return true;
            }
            std::array<Number, 4> at{};
            for (std::size_t c = 0; c < corners; ++c) {
                if (!number(c + 2, at[c])) return false;
            }
            if (corners == 4) {
                mesh_.tets.push_back({id, at});
            } else {
                mesh_.triangles.push_back({id, {at[0], at[1], at[2]}});
            }
            members_[{corners == 4 ? "solid" : "face", group}].push_back(id);
            return true;
        }
        static const std::set<std::string> solids{"chexa",  "cpenta", "cpyram", "cpyra", "cquad4",
                                                  "cquad8", "cquadr", "ctria6", "ctriar"};
        if (solids.contains(card.name)) ++mesh_.unusable[card.name];
        if (card.name.starts_with("cbar") || card.name.starts_with("cbeam") ||
            card.name.starts_with("crod") || card.name.starts_with("rbe") || card.name.starts_with("conm") ||
            card.name.starts_with("celas")) {
            ++mesh_.left_out[std::format("rows of {}", card.name)];
        }
        return true;  // materials, loads, and the rest of a study
    }

    /// "point 3: low tendon", and the same for solid and face.
    void name(std::string_view text) {
        const auto kind = next_word(text), number = next_word(text, " :");
        Number id = 0;
        if (read_number(number, id) && text.starts_with(": ")) {
            names_[{std::string(kind), id}] = text.substr(2);
        }
    }

    /// SET 3 = 1, 2, 5 THRU 9, and further lines after a comma. Only our own say what they are made of.
    bool set(std::string_view text) {
        std::string whole(trim(text));
        while (whole.ends_with(',')) {
            const auto more = next_line(rest_);
            if (!more) return false;
            whole += trim(*more);
        }
        std::string_view rest(whole);
        rest.remove_prefix(4);
        Number id = 0;
        if (!read_number(next_word(rest, " ="), id)) return false;
        if (!names_.contains({"point", id})) {
            ++mesh_.left_out["sets that do not say what they are made of"];
            return true;
        }
        auto& points = members_[{"point", id}];
        for (auto word = next_word(rest, " =,"); !word.empty(); word = next_word(rest, " =,")) {
            Number number = 0;
            if (!read_number(word, number)) return false;
            points.push_back(number);
        }
        return true;
    }

    /// Without names, groups only say something if there is more than one of the same kind.
    void add_groups() {
        std::map<std::string, int> count;
        for (const auto& [tag, members] : members_) ++count[tag.first];
        for (const auto& [tag, members] : members_) {
            const auto name = names_.find(tag);
            if (name != names_.end() && name->second.empty()) continue;
            if (name == names_.end() && count[tag.first] < 2) continue;
            auto& group = mesh_.group(name != names_.end() ? name->second
                                                           : std::format("{} {}", tag.first, tag.second));
            auto& list = tag.first == "point" ? group.points : group.elements;
            list.insert(list.end(), members.begin(), members.end());
        }
    }

    std::string_view rest_;
    const std::string& file_;
    bool complete_ = false, own_axes_ = false;
    RawMesh mesh_;
    std::map<std::pair<std::string, Number>, std::string> names_;
    std::map<std::pair<std::string, Number>, std::vector<Number>> members_;
};

/// A number that fits in 16 letters, with as many digits as possible. Nastran wants a point in it.
std::string real_16(double value) {
    for (int digits = 16;; --digits) {
        auto text = std::format("{:.{}g}", value, digits);
        if (text.find('.') == std::string::npos) {
            const auto power = std::min(text.find('e'), text.size());
            text.insert(power, ".");
        }
        if (text.size() <= 16) return text;
    }
}

}  // namespace

Outcome<RawMesh> read_nastran(std::string_view data, const std::string& file) {
    return Reader(data, file).read();
}

std::string write_nastran(const Mesh& mesh, std::string_view note) {
    std::string text = std::format("$ {}\n", note);
    // An element has one number for its material, so the first region wins. The report says so.
    std::vector<std::size_t> group(mesh.tets.size(), mesh.regions.size() + 1);
    for (std::size_t r = mesh.regions.size(); r-- > 0;) {
        for (const auto tet : mesh.regions[r].tets) group[static_cast<std::size_t>(tet)] = r + 1;
    }
    if (!mesh.regions.empty()) text += std::format("{}solid {}: \n", kNamed, mesh.regions.size() + 1);
    for (std::size_t r = 0; r < mesh.regions.size(); ++r) {
        const auto& region = mesh.regions[r];
        if (!region.tets.empty()) text += std::format("{}solid {}: {}\n", kNamed, r + 1, region.name);
        if (!region.faces.empty()) text += std::format("{}face {}: {}\n", kNamed, r + 1, region.name);
        if (region.points.empty()) continue;
        text += std::format("{}point {}: {}\nSET {} = ", kNamed, r + 1, region.name, r + 1);
        for (std::size_t i = 0; i < region.points.size(); ++i) {
            text += std::format("{}{}", i == 0 ? "" : i % 7 == 0 ? ",\n" : ",", region.points[i] + 1);
        }
        text += "\n";
    }
    text += "BEGIN BULK\n";
    for (std::size_t i = 0; i < mesh.points.size(); ++i) {
        const auto& p = mesh.points[i];
        text += std::format("GRID*   {:>16}{:16}{:>16}{:>16}\n*       {:>16}\n", i + 1, "", real_16(p[0]),
                            real_16(p[1]), real_16(p[2]));
    }
    std::size_t number = 0;
    for (std::size_t i = 0; i < mesh.tets.size(); ++i) {
        const auto& t = mesh.tets[i];
        text += std::format("CTETRA  {:>8}{:>8}{:>8}{:>8}{:>8}{:>8}\n", ++number, group[i], t[0] + 1,
                            t[1] + 1, t[2] + 1, t[3] + 1);
    }
    for (std::size_t r = 0; r < mesh.regions.size(); ++r) {
        for (const auto& t : mesh.regions[r].faces) {
            text += std::format("CTRIA3  {:>8}{:>8}{:>8}{:>8}{:>8}\n", ++number, r + 1, t[0] + 1, t[1] + 1,
                                t[2] + 1);
        }
    }
    return text + "ENDDATA\n";
}

}  // namespace matrix::geometry::formats
