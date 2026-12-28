#include "core/files/yaml.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <format>
#include <set>

#include "core/files/contains.hpp"
#include "core/files/yaml_node.hpp"

namespace matrix::yaml {
namespace {

constexpr std::size_t kLongLine = 100, kShortLine = 60;
constexpr long kMostValues = 5'000'000;  // a small file with repeated references can grow without limit

bool is_digit(char c) { return c >= '0' && c <= '9'; }

template <class Number>
bool reads_as(std::string_view word, Number& number) {
    if (word.starts_with('+')) word.remove_prefix(1);
    const auto [stop, error] = std::from_chars(word.data(), word.data() + word.size(), number);
    return error == std::errc{} && stop == word.data() + word.size();
}

struct Mistake {
    std::string text;
    int line;
};

Json to_json(const YAML::Node& node, long& left) {
    if (--left < 0) throw Mistake{"the file holds too many values", node.Mark().line};
    switch (node.Type()) {
        case YAML::NodeType::Sequence: {
            Json list = Json::array();
            for (const auto& entry : node) list.push_back(to_json(entry, left));
            return list;
        }
        case YAML::NodeType::Map: {
            Json fields = Json::object();
            std::set<std::string> known;  // a search in the ordered fields would be slow for long lists
            for (const auto& field : node) {
                const YAML::Node &key = field.first, &value = field.second;
                if (!key.IsScalar()) throw Mistake{"the name of a field is not plain text", key.Mark().line};
                if (!known.insert(key.Scalar()).second) {
                    throw Mistake{std::format("the field \"{}\" is there twice", key.Scalar()),
                                  key.Mark().line};
                }
                fields.get_ref<Json::object_t&>().emplace_back(key.Scalar(), to_json(value, left));
            }
            return fields;
        }
        case YAML::NodeType::Scalar:
            return node.Tag() == "?" ? meaning_of(node.Scalar()) : Json(node.Scalar());
        default:
            return nullptr;
    }
}

/// Other YAML readers, such as Python's, see a date or a yes in some words that are only text for us.
bool misread_elsewhere(const std::string& word) {
    static const std::set<std::string> flags{"yes", "Yes", "YES", "on",  "On",  "ON",
                                             "no",  "No",  "NO",  "off", "Off", "OFF"};
    if (flags.contains(word)) return true;
    return is_digit(word.front()) && word.find_first_not_of("0123456789-:._") == std::string::npos;
}

bool needs_quotes(const std::string& word) {
    if (word.empty() || !meaning_of(word).is_string() || misread_elsewhere(word)) return true;
    if (word.front() == '-' && (word.size() == 1 || word[1] == ' ' || word[1] == '-')) return true;
    if (holds(std::string_view("?:,[]{}#&*!|>'\"%@` "), word.front()) || word.back() == ' ') return true;
    if (word.back() == ':' || contains(word, ": ") || contains(word, " #")) return true;
    return std::ranges::any_of(word, [](char c) {
        return holds(std::string_view(",[]{}"), c) || (static_cast<unsigned char>(c) < 0x20) || c == 0x7F;
    });
}

std::string write_word(const Json& value) {
    if (!value.is_string()) return value.dump();
    const auto& word = value.get_ref<const std::string&>();
    return needs_quotes(word) ? value.dump() : word;
}

bool is_word(const Json& value) { return !value.is_structured() || value.empty(); }

void write_lines(const Json& value, const std::string& indent, std::string& text) {
    const auto write_value = [&](const Json& entry, const std::string& deeper) {
        // A few single values together stay on one line, because they read like one value.
        const std::string on_one_line = std::ranges::all_of(entry, is_word) ? write_short(entry) : "";
        const std::size_t most = entry.is_array() ? kLongLine : kShortLine;
        if (is_word(entry) || (!on_one_line.empty() && on_one_line.size() < most)) {
            text += " " + on_one_line + "\n";
        } else {
            text += "\n";
            write_lines(entry, deeper, text);
        }
    };
    if (value.is_object()) {
        for (const auto& [name, entry] : value.items()) {
            text += indent + write_word(name) + ":";
            write_value(entry, indent + "  ");
        }
        return;
    }
    for (const auto& entry : value) {
        text += indent + "-";
        if (is_word(entry)) {
            text += " " + write_short(entry) + "\n";
            continue;
        }
        // The first field stands beside the dash.
        const std::size_t start = text.size();
        write_lines(entry, indent + "  ", text);
        text.erase(start, indent.size() + 1);
    }
}

std::string first_letter_small(std::string text) {
    if (!text.empty())
        text.front() = static_cast<char>(std::tolower(static_cast<unsigned char>(text.front())));
    return text;
}

}  // namespace

Json meaning_of(const std::string& word) {
    if (word.empty() || word == "~" || word == "null" || word == "Null" || word == "NULL") return nullptr;
    if (word == "true" || word == "True" || word == "TRUE") return true;
    if (word == "false" || word == "False" || word == "FALSE") return false;
    const char first = word[word.front() == '-' || word.front() == '+' ? 1 : 0];
    if (!is_digit(first) && first != '.') return word;
    std::int64_t whole = 0;
    if (reads_as(word, whole)) return whole;
    double number = 0.0;
    if (reads_as(word, number) && std::isfinite(number)) return number;
    return word;
}

namespace {

Problem mistake(const std::string& name, const std::string& what, int line) {
    return {"E-CONFIG", std::format("{}, line {}: {}", name, line + 1, what), "Correct this line"};
}

}  // namespace

Outcome<Json> read(const std::string& text, const std::string& name) {
    try {
        return data_of(YAML::Load(text), name);
    } catch (const YAML::Exception& found) {
        return mistake(name, first_letter_small(found.msg), found.mark.line);
    }
}

Outcome<Json> data_of(const YAML::Node& node, const std::string& name) {
    try {
        long left = kMostValues;
        return to_json(node, left);
    } catch (const Mistake& found) {
        return mistake(name, found.text, found.line);
    } catch (const YAML::Exception& found) {
        return mistake(name, first_letter_small(found.msg), found.mark.line);
    }
}

std::string write(const Json& value, int indent) {
    if (is_word(value)) return write_word(value) + "\n";
    std::string text;
    write_lines(value, std::string(static_cast<std::size_t>(indent), ' '), text);
    return text;
}

std::string write_short(const Json& value) {
    if (!value.is_structured()) return write_word(value);
    std::string text = value.is_object() ? "{" : "[";
    for (const auto& [name, entry] : value.items()) {
        if (text.size() > 1) text += ", ";
        if (value.is_object()) text += write_word(name) + ": ";
        text += write_short(entry);
    }
    return text + (value.is_object() ? "}" : "]");
}

Outcome<Path> parse_path(std::string_view text) {
    Path path;
    const auto mistake = [&] {
        return Problem{"E-INPUT", std::format("\"{}\" is not a place in a file", text),
                       "Write it like steps[1].conditions[2].value"};
    };
    std::string_view rest = text;
    while (!rest.empty()) {
        if (rest.front() == '[') {
            const auto end = rest.find(']');
            if (end == std::string_view::npos || end == 1) return mistake();
            path.emplace_back(rest.substr(0, end + 1));
            rest.remove_prefix(end + 1);
        } else {
            const auto end = std::min(rest.find_first_of(".["), rest.size());
            if (end == 0) return mistake();
            path.emplace_back(rest.substr(0, end));
            rest.remove_prefix(end);
        }
        if (rest.starts_with('.')) {
            rest.remove_prefix(1);
            if (rest.empty() || rest.front() == '[') return mistake();
        } else if (!rest.empty() && rest.front() != '[') {
            return mistake();
        }
    }
    if (path.empty()) return mistake();
    return path;
}

const Json* find(const Json& root, const Path& path) {
    const Json* here = &root;
    for (const auto& step : path) {
        if (!step.starts_with('[')) {
            const auto found = here->find(step);
            if (!here->is_object() || found == here->end()) return nullptr;
            here = &*found;
            continue;
        }
        if (!here->is_array()) return nullptr;
        const std::string inside = step.substr(1, step.size() - 2);
        std::size_t place = 0;
        if (!reads_as(inside, place)) {
            const auto found = std::ranges::find_if(*here, [&](const Json& entry) {
                if (!entry.is_object()) return false;
                return (entry.contains("id") && entry["id"] == inside) ||
                       (entry.contains("name") && entry["name"] == inside);
            });
            place = static_cast<std::size_t>(found - here->begin());
        }
        if (place >= here->size()) return nullptr;
        here = &(*here)[place];
    }
    return here;
}

}  // namespace matrix::yaml
