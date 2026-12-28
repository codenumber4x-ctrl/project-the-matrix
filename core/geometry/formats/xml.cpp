#include "core/geometry/formats/xml.hpp"

#include <algorithm>
#include <array>

#include "core/geometry/formats/text.hpp"

namespace matrix::geometry::formats {
namespace {

constexpr std::array<std::pair<std::string_view, char>, 5> kMarks{
    {{"&lt;", '<'}, {"&gt;", '>'}, {"&quot;", '"'}, {"&apos;", '\''}, {"&amp;", '&'}}};

std::string plain(std::string_view text) {
    std::string result;
    while (!text.empty()) {
        const auto mark =
            std::ranges::find_if(kMarks, [&](const auto& m) { return text.starts_with(m.first); });
        result += mark == kMarks.end() ? text.front() : mark->second;
        text.remove_prefix(mark == kMarks.end() ? 1 : mark->first.size());
    }
    return result;
}

class Parser {
  public:
    explicit Parser(std::string_view text) : rest_(text) {}

    std::optional<Xml> document() {
        Xml root;
        if (!skip_notes() || !element(root, 0)) return std::nullopt;
        return root;
    }

  private:
    bool take(std::string_view text) {
        if (!rest_.starts_with(text)) return false;
        rest_.remove_prefix(text.size());
        return true;
    }
    bool skip_past(std::string_view text) {
        const auto at = rest_.find(text);
        if (at == std::string_view::npos) return false;
        rest_.remove_prefix(at + text.size());
        return true;
    }
    /// Comments, the first line, and space between elements.
    bool skip_notes() {
        while (true) {
            rest_.remove_prefix(std::min(rest_.find_first_not_of(" \t\r\n"), rest_.size()));
            if (take("<!--")) {
                if (!skip_past("-->")) return false;
            } else if (rest_.starts_with("<?") || rest_.starts_with("<!")) {
                if (!skip_past(">")) return false;
            } else {
                return true;
            }
        }
    }
    bool attributes(Xml& xml) {
        while (true) {
            rest_.remove_prefix(std::min(rest_.find_first_not_of(" \t\r\n"), rest_.size()));
            if (rest_.empty() || rest_.front() == '>' || rest_.front() == '/') return !rest_.empty();
            const auto equals = rest_.find('=');
            if (equals == std::string_view::npos) return false;
            const auto name = trim(rest_.substr(0, equals));
            rest_ = rest_.substr(equals + 1);
            rest_.remove_prefix(std::min(rest_.find_first_not_of(" \t\r\n"), rest_.size()));
            if (rest_.empty() || (rest_.front() != '"' && rest_.front() != '\'')) return false;
            const auto end = rest_.find(rest_.front(), 1);
            if (end == std::string_view::npos) return false;
            xml.attributes[std::string(name)] = plain(rest_.substr(1, end - 1));
            rest_.remove_prefix(end + 1);
        }
    }
    bool element(Xml& xml, int depth) {
        if (depth > 100 || !take("<")) return false;  // a damaged file must not use up all memory
        const auto end = rest_.find_first_of(" \t\r\n/>");
        if (end == 0 || end == std::string_view::npos) return false;
        xml.name = rest_.substr(0, end);
        rest_.remove_prefix(end);
        if (!attributes(xml)) return false;
        if (take("/>")) return true;
        if (!take(">")) return false;
        const std::string closing = "</" + xml.name;
        if (xml.name == "AppendedData") {
            const auto last = rest_.rfind(closing);
            if (last == std::string_view::npos) return false;
            xml.content = rest_.substr(0, last);
            rest_.remove_prefix(last);
        }
        const auto start = rest_;
        while (true) {
            if (!skip_notes()) return false;
            if (rest_.starts_with(closing)) break;
            if (rest_.starts_with("<")) {
                if (!element(xml.children.emplace_back(), depth + 1)) return false;
            } else {
                const auto next = rest_.find('<');
                if (next == std::string_view::npos) return false;
                rest_.remove_prefix(next);
            }
        }
        if (xml.content.empty()) xml.content = trim(start.substr(0, start.find('<')));
        return skip_past(">");
    }

    std::string_view rest_;
};

}  // namespace

const Xml* Xml::child(std::string_view wanted) const {
    const auto found = std::ranges::find(children, wanted, &Xml::name);
    return found == children.end() ? nullptr : &*found;
}

std::string Xml::attribute(std::string_view wanted) const {
    const auto found = attributes.find(wanted);
    return found == attributes.end() ? "" : found->second;
}

std::optional<Xml> parse_xml(std::string_view text) { return Parser(text).document(); }

std::string xml_text(std::string_view text) {
    std::string result;
    for (const char c : text) {
        const auto mark = std::ranges::find(kMarks, c, &std::pair<std::string_view, char>::second);
        if (mark == kMarks.end()) {
            result += c;
        } else {
            result += mark->first;
        }
    }
    return result;
}

}  // namespace matrix::geometry::formats
