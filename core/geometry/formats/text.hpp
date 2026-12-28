#pragma once

#include <algorithm>
#include <charconv>
#include <cmath>
#include <filesystem>
#include <format>
#include <optional>
#include <string>
#include <string_view>

#include "core/errors/outcome.hpp"
#include "core/geometry/shapes.hpp"

/// Small helpers that all readers of text files share.
namespace matrix::geometry::formats {

inline Problem damaged(std::string_view file, std::string_view reason) {
    return {"E-READ", std::format("{} cannot be read: {}", file, reason),
            "Export the file again from the program that made it"};
}

inline std::string lower(std::string_view text) {
    std::string result(text);
    for (char& c : result) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return result;
}

inline std::string ending_of(const std::filesystem::path& path) { return lower(path.extension().string()); }

inline std::string_view trim(std::string_view text) {
    const auto start = text.find_first_not_of(" \t\r\n");
    if (start == std::string_view::npos) return {};
    return text.substr(start, text.find_last_not_of(" \t\r\n") - start + 1);
}

/// Takes the next word off the front. Empty at the end.
inline std::string_view next_word(std::string_view& text, std::string_view gaps = " \t\r\n") {
    const auto start = text.find_first_not_of(gaps);
    if (start == std::string_view::npos) return text = {};
    text.remove_prefix(start);
    const auto word = text.substr(0, text.find_first_of(gaps));
    text.remove_prefix(word.size());
    return word;
}

/// False if the word is anything but one whole number of this type.
bool read_number(std::string_view word, auto& number) {
    if (word.starts_with('+') && !word.starts_with("+-")) word.remove_prefix(1);
    const auto [stop, error] = std::from_chars(word.data(), word.data() + word.size(), number);
    return error == std::errc{} && stop == word.data() + word.size();
}

inline bool finite(const Point& p) {
    return std::ranges::all_of(p, [](double x) { return std::isfinite(x); });
}

inline bool read_point(std::string_view& text, Point& p, std::string_view gaps = " \t\r\n") {
    return std::ranges::all_of(p, [&](double& x) { return read_number(next_word(text, gaps), x); }) &&
           finite(p);
}

/// Takes the next line off the front, without its end. Nothing at the end of the text.
inline std::optional<std::string_view> next_line(std::string_view& text) {
    if (text.empty()) return std::nullopt;
    const auto end = std::min(text.find('\n'), text.size());
    auto line = text.substr(0, end);
    text.remove_prefix(std::min(end + 1, text.size()));
    if (line.ends_with('\r')) line.remove_suffix(1);
    return line;
}

}  // namespace matrix::geometry::formats
