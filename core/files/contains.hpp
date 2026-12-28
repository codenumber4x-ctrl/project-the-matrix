#pragma once

#include <algorithm>
#include <string_view>

// C++23 has both of these. We build with C++20.
namespace matrix {

template <class Range, class Value>
[[nodiscard]] bool holds(const Range& range, const Value& value) {
    return std::ranges::find(range, value) != std::ranges::end(range);
}

[[nodiscard]] inline bool contains(std::string_view text, std::string_view part) {
    return text.find(part) != std::string_view::npos;
}

}  // namespace matrix
