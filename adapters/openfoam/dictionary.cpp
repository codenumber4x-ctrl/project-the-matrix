#include "adapters/openfoam/dictionary.hpp"

#include <algorithm>
#include <cctype>
#include <format>
#include <optional>

namespace matrix::openfoam {
namespace {

bool is_space(char c) { return std::isspace(static_cast<unsigned char>(c)) != 0; }

std::string value_text(const Json& value) {
    if (value.is_string()) {
        const auto& text = value.get_ref<const std::string&>();
        return text.empty() ? "\"\"" : text;
    }
    if (value.is_number_float()) return std::format("{}", value.get<double>());
    if (value.is_object()) return "{ " + write_entries(value, -1) + "}";
    if (!value.is_array()) return value.dump();
    std::string text = "(";
    for (const auto& one : value) text += (text.size() > 1 ? " " : "") + value_text(one);
    return text + ")";
}

/// Goes through a file once, from its start to its end.
class Reader {
  public:
    explicit Reader(std::string_view text) : text_(text) {}

    Outcome<Json> entries(bool in_block) {
        Json all = Json::object();
        while (true) {
            skip_space();
            if (at_end()) return in_block ? Outcome<Json>(wrong("A block is not closed")) : all;
            const char c = text_[at_];
            if (c == '}') {
                ++at_;
                return in_block ? Outcome<Json>(all) : wrong("A block ends that did not begin");
            }
            if (c == ';') {
                ++at_;
            } else if (auto problem = entry(all)) {
                return *problem;
            }
        }
    }

  private:
    [[nodiscard]] bool at_end() const { return at_ >= text_.size(); }
    [[nodiscard]] Problem wrong(const std::string& what) const {
        const auto line = 1 + std::ranges::count(text_.substr(0, std::min(at_, text_.size())), '\n');
        return {"E-READ", std::format("{} in line {}", what, line), "Correct the file"};
    }

    void skip_space() {
        while (!at_end()) {
            if (is_space(text_[at_])) {
                ++at_;
            } else if (text_.substr(at_, 2) == "//") {
                at_ = std::min(text_.find('\n', at_), text_.size());
            } else if (text_.substr(at_, 2) == "/*") {
                const auto end = text_.find("*/", at_ + 2);
                at_ = end == std::string_view::npos ? text_.size() : end + 2;
            } else {
                return;
            }
        }
    }

    std::string quoted() {
        const auto start = at_;
        at_ = std::min(text_.find('"', at_ + 1), text_.size() - 1) + 1;
        return std::string(text_.substr(start, at_ - start));
    }

    /// Brackets belong to a name, as in div(phi,U).
    std::string name() {
        if (text_[at_] == '"') return quoted();
        const auto start = at_;
        int open = 0;
        for (; !at_end(); ++at_) {
            const char c = text_[at_];
            if (c == '(') ++open;
            if (c == ')') --open;
            if (c == ';' || c == '{' || c == '}' || open < 0 || (open == 0 && is_space(c))) break;
        }
        return std::string(text_.substr(start, at_ - start));
    }

    std::optional<Problem> entry(Json& all) {
        const auto key = name();
        if (key.empty()) return wrong("A sign stands where a name should be");
        if (key.starts_with('#')) {
            const auto end = std::min(text_.find('\n', at_), text_.size());
            while (at_ < end && is_space(text_[at_])) ++at_;
            all[key] = std::string(text_.substr(at_, end - at_));
            at_ = end;
            return std::nullopt;
        }
        skip_space();
        if (!at_end() && text_[at_] == '{') {
            ++at_;
            auto block = entries(true);
            if (!block) return block.problem();
            all[key] = std::move(block.value());
            return std::nullopt;
        }
        auto text = value();
        if (!text) return wrong(std::format("The value of {} does not end with ;", key));
        all[key] = std::move(*text);
        return std::nullopt;
    }

    /// Up to the ; that ends it. Comments and breaks of lines become one space.
    std::optional<std::string> value() {
        std::string all;
        int open = 0;
        while (true) {
            const auto before = at_;
            skip_space();
            if (at_end()) return std::nullopt;
            const char c = text_[at_];
            if (open == 0 && c == '}') return std::nullopt;
            if (open == 0 && c == ';') break;
            if (at_ > before && !all.empty()) all += ' ';
            if (c == '"') {
                all += quoted();
                continue;
            }
            if (std::string_view("({[").find(c) != std::string_view::npos) ++open;
            if (std::string_view(")}]").find(c) != std::string_view::npos) --open;
            all += c;
            ++at_;
        }
        ++at_;
        return all;
    }

    std::string_view text_;
    std::size_t at_ = 0;
};

}  // namespace

std::string write_entries(const Json& entries, int depth) {
    const bool one_line = depth < 0;
    const std::string indent(one_line ? 0 : 4 * static_cast<std::size_t>(depth), ' ');
    std::string text;
    for (const auto& [name, value] : entries.items()) {
        if (value.is_null()) continue;
        if (name.starts_with('#')) {
            text += std::format("\n{}{} {}\n", indent, name, value_text(value));
        } else if (value.is_object() && !one_line) {
            text += std::format("{0}{1}\n{0}{{\n{2}{0}}}\n", indent, name, write_entries(value, depth + 1));
        } else if (value.is_object()) {
            text += name + " " + value_text(value) + " ";
        } else {
            text += indent + name + " " + value_text(value) + (one_line ? "; " : ";\n");
        }
    }
    return text;
}

std::string write_file(const std::string& name, const std::string& kind, const Json& entries) {
    const Json head{
        {"FoamFile", {{"version", "2.0"}, {"format", "ascii"}, {"class", kind}, {"object", name}}}};
    return write_entries(head) + "\n" + write_entries(entries);
}

Outcome<Json> read_entries(std::string_view text, const std::string& file) {
    auto all = Reader(text).entries(false);
    if (all) return all;
    auto problem = all.problem();
    problem.text = file + ": " + problem.text;
    return problem;
}

void lay_over(Json& entries, const Json& changes) {
    for (const auto& [name, value] : changes.items()) {
        if (value.is_null()) {
            entries.erase(name);
        } else if (value.is_object() && entries.contains(name) && entries[name].is_object()) {
            lay_over(entries[name], value);
        } else {
            entries[name] = value;
        }
    }
}

}  // namespace matrix::openfoam
