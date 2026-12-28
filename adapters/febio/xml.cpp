#include "adapters/febio/xml.hpp"

#include <format>

namespace matrix::febio {
namespace {

constexpr std::pair<std::string_view, std::string_view> kMarks[] = {
    {"&lt;", "<"}, {"&gt;", ">"}, {"&quot;", "\""}, {"&apos;", "'"}, {"&amp;", "&"}};

std::string replaced(std::string text, std::string_view from, std::string_view to) {
    for (auto at = text.find(from); at != std::string::npos; at = text.find(from, at + to.size())) {
        text.replace(at, from.size(), to);
    }
    return text;
}

std::string plain(std::string_view text) {
    std::string out(text);
    for (const auto& [mark, letter] : kMarks) out = replaced(std::move(out), mark, letter);
    return out;
}

std::string safe(std::string text) {
    text = replaced(std::move(text), "&", "&amp;");
    for (const auto& [mark, letter] : kMarks) {
        if (letter != "&") text = replaced(std::move(text), letter, mark);
    }
    return text;
}

struct Damaged {};

class Reader {
  public:
    explicit Reader(std::string_view text) : rest_(text) {}

    Element element() {
        skip_spaces();
        take("<");
        Element one{.tag = name(), .attributes = {}, .text = {}, .children = {}};
        for (skip_spaces(); !rest_.starts_with('>') && !rest_.starts_with("/>"); skip_spaces()) {
            const auto key = name();
            take("=\"");
            one.attributes[key] = plain(until('"'));
            take("\"");
        }
        if (rest_.starts_with("/>")) {
            take("/>");
            return one;
        }
        take(">");
        while (true) {
            const auto text = until('<');
            if (rest_.starts_with("</")) {
                if (one.children.empty()) one.text = plain(text);
                take("</");
                if (name() != one.tag) throw Damaged{};
                take(">");
                return one;
            }
            one.children.push_back(element());
        }
    }

  private:
    void skip_spaces() { rest_.remove_prefix(std::min(rest_.find_first_not_of(" \t\r\n"), rest_.size())); }
    void take(std::string_view wanted) {
        if (!rest_.starts_with(wanted)) throw Damaged{};
        rest_.remove_prefix(wanted.size());
    }
    std::string_view until(char end) {
        const auto at = rest_.find(end);
        if (at == std::string_view::npos) throw Damaged{};
        const auto found = rest_.substr(0, at);
        rest_.remove_prefix(at);
        return found;
    }
    std::string name() {
        const auto end = std::min(rest_.find_first_of(" \t\r\n=/>"), rest_.size());
        if (end == 0) throw Damaged{};
        const auto found = std::string(rest_.substr(0, end));
        rest_.remove_prefix(end);
        return found;
    }
    std::string_view rest_;
};

void write(const Element& element, std::string& out) {
    out += "<" + element.tag;
    for (const auto& [name, value] : element.attributes) out += std::format(" {}=\"{}\"", name, safe(value));
    if (element.children.empty() && element.text.empty()) {
        out += "/>\n";
        return;
    }
    out += ">";
    if (element.children.empty()) {
        out += safe(element.text);
    } else {
        out += "\n";
        for (const auto& child : element.children) write(child, out);
    }
    out += "</" + element.tag + ">\n";
}

}  // namespace

std::string Element::attribute(std::string_view name) const {
    const auto found = attributes.find(name);
    return found != attributes.end() ? found->second : "";
}

Outcome<Element> read_element(std::string_view text) {
    try {
        return Reader(text).element();
    } catch (const Damaged&) {
        return Problem{"E-READ", "The solver file is damaged", "Write it again"};
    }
}

std::string write_element(const Element& element) {
    std::string out;
    write(element, out);
    return out;
}

}  // namespace matrix::febio
