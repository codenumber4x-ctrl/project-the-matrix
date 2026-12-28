// Changes one value inside the text of a YAML file, and leaves every other letter as the user wrote it. The
// parser tells where each value starts. Where it ends is found here. Afterwards the new text is read again
// and compared with the wanted content, so an unusual layout can lead to a refusal, but never to a spoiled
// file.
#include <yaml-cpp/yaml.h>

#include <algorithm>
#include <charconv>
#include <format>
#include <utility>

#include "core/files/contains.hpp"
#include "core/files/yaml.hpp"

namespace matrix::yaml {
namespace {

using std::size_t;
constexpr auto kNone = std::string::npos;
constexpr size_t kLongLine = 100;

struct Range {
    size_t begin = 0;
    size_t end = 0;
};

class Editor {
  public:
    explicit Editor(const std::string& text) : text_(text), root_(YAML::Load(text)) {}

    /// Empty if this layout is not understood.
    std::string set(const Path& path, const Json& value) {
        size_t depth = path.size();
        while (!node_at(path, depth).IsDefined()) --depth;
        if (depth == path.size()) return replace(path, value);
        // Fields that do not exist yet are added in one piece.
        Json rest = value;
        for (size_t i = path.size() - 1; i > depth; --i) rest = wrapped(path[i], rest);
        const auto parent = node_at(path, depth);
        if (!parent.IsNull()) return add(parent, path[depth], rest);
        return replace(Path(path.begin(), path.begin() + long(depth)), wrapped(path[depth], rest));
    }

    std::string remove(const Path& path) {
        const auto parent = node_at(path, path.size() - 1);
        const auto pieces = pieces_of(parent);
        const auto at = place_in(parent, path.back());
        if (at >= pieces.size()) return {};
        if (pieces.size() == 1 && path.size() > 1) {
            return replace(Path(path.begin(), path.end() - 1),
                           parent.IsMap() ? Json::object() : Json::array());
        }
        const bool last = at + 1 == pieces.size();
        if (!is_flow(parent)) {
            const size_t line = line_start(pieces[at].begin);
            if (text_.find_first_not_of(' ', line) == pieces[at].begin) {
                return cut({line, line_end(pieces[at].end)});
            }
            return last ? std::string{} : cut({pieces[at].begin, pieces[at + 1].begin});
        }
        return cut(last ? Range{pieces[at - 1].end, pieces[at].end}
                        : Range{pieces[at].begin, pieces[at + 1].begin});
    }

    ListPlace list(const std::string& field) {
        ListPlace place;
        const auto pieces = pieces_of(root_);
        const auto at = root_.IsMap() ? place_in(root_, field) : pieces.size();
        if (at >= pieces.size()) return {text_.size(), text_.size(), {}};
        place.field = line_start(pieces[at].begin);
        place.end = line_end(pieces[at].end);
        const auto node = root_[field];
        if (node.IsSequence() && !is_flow(node)) {
            for (const auto& piece : pieces_of(node)) place.entries.push_back(line_start(piece.begin));
        }
        return place;
    }

  private:
    static Json wrapped(const std::string& step, const Json& value) {
        if (step.starts_with('[')) return Json::array({value});
        Json fields = Json::object();
        fields[step] = value;
        return fields;
    }

    static size_t place_in(const YAML::Node& parent, const std::string& step) {
        size_t at = 0;
        if (parent.IsMap()) {
            for (const auto& entry : parent) {
                if (entry.first.Scalar() == step) return at;
                ++at;
            }
            return kNone;
        }
        if (!parent.IsSequence() || !step.starts_with('[')) return kNone;
        const std::string inside = step.substr(1, step.size() - 2);
        const auto [stop, error] = std::from_chars(inside.data(), inside.data() + inside.size(), at);
        if (error == std::errc{} && stop == inside.data() + inside.size()) return at;
        at = 0;
        for (const auto& entry : parent) {
            for (const char* field : {"id", "name"}) {
                if (entry.IsMap() && entry[field].IsDefined() && entry[field].IsScalar() &&
                    entry[field].Scalar() == inside) {
                    return at;
                }
            }
            ++at;
        }
        return kNone;
    }

    [[nodiscard]] YAML::Node node_at(const Path& path, size_t depth) const {
        YAML::Node here(root_);
        for (size_t i = 0; i < depth; ++i) {
            const auto at = place_in(here, path[i]);
            if (at >= here.size()) return YAML::Node(YAML::NodeType::Undefined);
            if (here.IsMap()) {
                auto entry = here.begin();
                std::advance(entry, long(at));
                here.reset(entry->second);
            } else {
                here.reset(static_cast<const YAML::Node&>(here)[at]);
            }
        }
        return here;
    }

    static size_t start_of(const YAML::Node& node) { return static_cast<size_t>(node.Mark().pos); }
    [[nodiscard]] char letter(size_t at) const { return at < text_.size() ? text_[at] : '\n'; }
    [[nodiscard]] bool is_flow(const YAML::Node& node) const {
        return node.IsMap() ? letter(start_of(node)) == '{' : letter(start_of(node)) == '[';
    }
    [[nodiscard]] size_t line_start(size_t at) const {
        const auto found = at == 0 ? kNone : text_.rfind('\n', at - 1);
        return found == kNone ? 0 : found + 1;
    }
    /// After the end of the line.
    [[nodiscard]] size_t line_end(size_t at) const {
        const auto found = text_.find('\n', at);
        return found == kNone ? text_.size() : found + 1;
    }
    [[nodiscard]] size_t trimmed(size_t begin, size_t end) const {
        while (end > begin && holds(std::string_view(" \t\r\n"), text_[end - 1])) --end;
        return end;
    }

    [[nodiscard]] size_t end_of_quotes(size_t at) const {
        const char quote = text_[at];
        for (++at; at < text_.size(); ++at) {
            if (quote == '"' && text_[at] == '\\') {
                ++at;
            } else if (text_[at] == quote) {
                if (quote == '"' || letter(at + 1) != '\'') return at + 1;
                ++at;
            }
        }
        return at;
    }

    [[nodiscard]] size_t end_of_brackets(size_t at) const {
        int depth = 0;
        while (at < text_.size()) {
            const char c = text_[at];
            const char before = at == 0 ? '\n' : text_[at - 1];
            if ((c == '"' || c == '\'') && holds(std::string_view(" \n[{,:"), before)) {
                at = end_of_quotes(at);
                continue;
            }
            if (c == '#' && (before == ' ' || before == '\n')) {
                at = line_end(at);
                continue;
            }
            if (c == '[' || c == '{') ++depth;
            if ((c == ']' || c == '}') && --depth == 0) return at + 1;
            ++at;
        }
        return at;
    }

    /// A word without quotes on one line. `inside`: between brackets, where a comma ends it.
    [[nodiscard]] size_t end_of_word(size_t begin, bool inside) const {
        size_t at = begin;
        for (; at < text_.size() && text_[at] != '\n'; ++at) {
            if (inside && holds(std::string_view(",[]{}"), text_[at])) break;
            if (text_[at] == '#' && at > begin && text_[at - 1] == ' ') break;
            if (text_[at] == ':' && holds(std::string_view(" \n"), letter(at + 1))) break;
        }
        return trimmed(begin, at);
    }

    /// The lines from here on that stand further to the right than `column`, or at it when `also` says so.
    template <class Also>
    [[nodiscard]] size_t end_of_lines(size_t begin, size_t column, Also also) const {
        size_t end = trimmed(begin, line_end(begin));
        for (size_t line = line_end(begin); line < text_.size(); line = line_end(line)) {
            const size_t first = text_.find_first_not_of(' ', line);
            const char c = letter(first);
            if (c == '\n' || c == '\r' || c == '#') continue;  // belongs to it only if more follows
            const size_t indent = first - line;
            if (indent < column || (indent == column && !also(first))) break;
            end = trimmed(line, line_end(line));
        }
        return end;
    }

    /// `holder`: the column of the field or dash that this value belongs to.
    [[nodiscard]] Range range_of(const YAML::Node& node, bool inside, size_t holder) const {
        const size_t begin = start_of(node);
        const char c = letter(begin);
        const auto never = [](size_t) { return false; };
        if (c == '[' || c == '{') return {begin, end_of_brackets(begin)};
        // A table may start with a name in quotes.
        if (node.IsScalar() && (c == '"' || c == '\'')) return {begin, end_of_quotes(begin)};
        if (c == '|' || c == '>') {
            size_t end = trimmed(begin, line_end(begin));
            for (size_t line = line_end(begin); line < text_.size(); line = line_end(line)) {
                const size_t first = text_.find_first_not_of(' ', line);
                if (letter(first) == '\n' || letter(first) == '\r') continue;
                if (first == kNone || first - line <= holder) break;  // a # is text here
                end = trimmed(line, line_end(line));
            }
            return {begin, end};
        }
        if (node.IsScalar()) {
            const size_t end = end_of_word(begin, inside);
            if (inside || text_.substr(begin, end - begin) == node.Scalar()) return {begin, end};
            return {begin, end_of_lines(begin, holder, never)};  // text that goes on in the next line
        }
        const size_t column = begin - line_start(begin);
        const bool is_list = node.IsSequence();
        return {begin, end_of_lines(begin, column, [&](size_t first) {
                    return is_list ==
                           (text_[first] == '-' && holds(std::string_view(" \n"), letter(first + 1)));
                })};
    }

    [[nodiscard]] Range value_range(const YAML::Node& key, const YAML::Node& value, bool inside) const {
        const size_t name = start_of(key);
        const size_t column = name - line_start(name);
        const size_t name_end = range_of(key, inside, column).end;
        const size_t colon = text_.find(':', name_end);
        if (value.IsNull() && value.Mark().is_null()) return {colon + 1, colon + 1};
        // An empty value has the place of what comes next. A reference has the place of what it refers to.
        if (value.IsNull()) {
            const size_t begin = text_.find_first_not_of(' ', colon + 1);
            const size_t end = end_of_word(begin, inside);
            if (begin >= line_end(colon) - 1 || end <= begin || letter(begin) == '#')
                return {colon + 1, colon + 1};
            return {begin, end};
        }
        if (start_of(value) <= colon) return {kNone, kNone};
        return range_of(value, inside, column);
    }

    /// Each entry of a list, with its dash, or each field with its value.
    [[nodiscard]] std::vector<Range> pieces_of(const YAML::Node& parent) const {
        std::vector<Range> pieces;
        const bool inside = (parent.IsMap() || parent.IsSequence()) && parent.size() > 0 && is_flow(parent);
        if (parent.IsMap()) {
            for (const auto& entry : parent) {
                const Range value = value_range(entry.first, entry.second, inside);
                if (value.end == kNone) return {};
                pieces.push_back({start_of(entry.first), value.end});
            }
        } else if (parent.IsSequence()) {
            const size_t column = start_of(parent) - line_start(start_of(parent));
            for (const auto& entry : parent) {
                const Range value = range_of(entry, inside, column);
                pieces.push_back(
                    {inside ? value.begin : text_.rfind('-', value.begin == 0 ? 0 : value.begin - 1),
                     value.end});
            }
        }
        return pieces;
    }

    [[nodiscard]] std::string cut(Range range) const { return with(range, ""); }
    [[nodiscard]] std::string with(Range range, const std::string& in_place) const {
        return text_.substr(0, range.begin) + in_place + text_.substr(range.end);
    }

    [[nodiscard]] std::string replace(const Path& path, const Json& value) const {
        const auto parent = node_at(path, path.size() - 1);
        const auto node = node_at(path, path.size());
        const bool inside = is_flow(parent);
        if (parent.IsMap()) {
            auto entry = parent.begin();
            std::advance(entry, long(place_in(parent, path.back())));
            const Range range = value_range(entry->first, entry->second, inside);
            if (range.end == kNone) return {};
            return with(range, (range.begin == range.end ? " " : "") + write_short(value));
        }
        if (node.Mark().is_null()) return {};
        const size_t column = start_of(parent) - line_start(start_of(parent));
        return with(range_of(node, inside, column), write_short(value));
    }

    [[nodiscard]] std::string add(const YAML::Node& parent, const std::string& step,
                                  const Json& value) const {
        const bool to_list = step.starts_with('[');
        if (to_list != parent.IsSequence() || (!to_list && !parent.IsMap())) return {};
        const std::string short_text = write_short(value);
        if (is_flow(parent)) {
            const size_t end = end_of_brackets(start_of(parent)) - 1;
            const size_t from = trimmed(0, end);
            const bool first = parent.size() == 0 || text_[from - 1] == ',';
            return with({from, end},
                        (first ? "" : ", ") + (to_list ? "" : write_short(step) + ": ") + short_text);
        }
        const auto pieces = pieces_of(parent);
        if (pieces.empty()) return {};
        const size_t column = pieces.front().begin - line_start(pieces.front().begin);
        const size_t after = line_end(pieces.back().end);
        const bool one_line = to_list && short_text.size() < kLongLine;
        const std::string lines = one_line ? std::string(column, ' ') + "- " + short_text + "\n"
                                           : write(wrapped(step, value), static_cast<int>(column));
        const bool open_line = after > 0 && text_[after - 1] != '\n';
        return with({after, after}, (open_line ? "\n" : "") + lines);
    }

    const std::string& text_;
    YAML::Node root_;
};

Outcome<std::string> change(const std::string& text, const Path& path, const Json* value) {
    auto wanted = read(text, "This file");
    if (!wanted) return wanted.problem();
    const bool was_empty = wanted.value().is_null();
    if (path.empty() || !put(wanted.value(), path, value)) {
        return Problem{"E-NOTFOUND", std::format("There is no {} here", to_text(path)),
                       "Check the name and the number"};
    }
    const Problem refused{"E-CONFIG",
                          std::format("{} is written in a way that cannot be changed safely", to_text(path)),
                          "Change it in a text editor"};
    std::string changed;
    if (was_empty) {
        changed = text + (text.empty() || text.ends_with('\n') ? "" : "\n") + write(wanted.value());
    } else {
        try {
            Editor editor(text);
            changed = value != nullptr ? editor.set(path, *value) : editor.remove(path);
        } catch (const YAML::Exception&) {
            return refused;
        }
    }
    if (changed.empty() && !wanted.value().empty()) return refused;
    const auto now = read(changed, "");
    if (!now) return refused;
    const bool both_empty = now.value().empty() && wanted.value().empty();
    if (now.value() != wanted.value() && !both_empty) return refused;
    return changed;
}

}  // namespace

bool put(Json& root, const Path& path, const Json* value) {
    Json* here = &root;
    for (size_t i = 0; i < path.size(); ++i) {
        const bool last = i + 1 == path.size();
        const bool in_list = path[i].starts_with('[');
        if (here->is_null()) *here = in_list ? Json::array() : Json::object();
        if (in_list ? !here->is_array() : !here->is_object()) return false;
        const Json* there = find(*here, {path[i]});
        if (last && value == nullptr) {
            if (there == nullptr) return false;
            in_list ? static_cast<void>(here->erase(here->begin() + (there - &here->front())))
                    : static_cast<void>(here->erase(path[i]));
            return true;
        }
        if (there == nullptr) {
            if (!in_list) {
                (*here)[path[i]] = nullptr;
            } else if (path[i] == std::format("[{}]", here->size())) {
                here->push_back(nullptr);
            } else {
                return false;
            }
            there = in_list ? &here->back() : &(*here)[path[i]];
        }
        here = const_cast<Json*>(there);
    }
    *here = *value;
    return true;
}

std::string to_text(const Path& path) {
    std::string text;
    for (const auto& step : path) text += (text.empty() || step.starts_with('[') ? "" : ".") + step;
    return text;
}

Outcome<std::string> set(const std::string& text, const Path& path, const Json& value) {
    return change(text, path, &value);
}

Outcome<std::string> remove(const std::string& text, const Path& path) { return change(text, path, nullptr); }

ListPlace find_list(const std::string& text, const std::string& field) {
    if (YAML::Load(text).IsNull()) return {text.size(), text.size(), {}};
    return Editor(text).list(field);
}

}  // namespace matrix::yaml
