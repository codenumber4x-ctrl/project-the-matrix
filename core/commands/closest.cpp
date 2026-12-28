#include "core/commands/closest.hpp"

#include <algorithm>
#include <cctype>
#include <format>
#include <numeric>
#include <utility>

namespace matrix {
namespace {

std::string plain(const std::string& word) {
    std::string result;
    for (const char c : word) {
        if (c != '_' && c != '-' && c != ' ') {
            result += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        }
    }
    return result;
}

/// Letters to add, remove, or change, or neighbours to exchange (Damerau and Levenshtein).
std::size_t distance(const std::string& a, const std::string& b) {
    std::vector<std::size_t> earlier, last(b.size() + 1), row(b.size() + 1);
    std::iota(last.begin(), last.end(), std::size_t{0});
    for (std::size_t i = 0; i < a.size(); ++i) {
        row[0] = i + 1;
        for (std::size_t j = 0; j < b.size(); ++j) {
            const std::size_t changed = last[j] + (a[i] == b[j] ? 0 : 1);
            row[j + 1] = std::min({changed, last[j + 1] + 1, row[j] + 1});
            if (i > 0 && j > 0 && a[i] == b[j - 1] && a[i - 1] == b[j]) {
                row[j + 1] = std::min(row[j + 1], earlier[j - 1] + 1);
            }
        }
        earlier = std::exchange(last, row);
    }
    return last.back();
}

}  // namespace

std::string closest(const std::string& word, const std::vector<std::string>& known) {
    const std::string wanted = plain(word);
    std::string best;
    std::size_t least = std::max<std::size_t>(wanted.size() / 3, 1) + 1;
    for (const auto& candidate : known) {
        const std::size_t now = distance(wanted, plain(candidate));
        if (now < least) {
            least = now;
            best = candidate;
        }
    }
    return best;
}

std::string did_you_mean(const std::string& word, const std::vector<std::string>& known) {
    const std::string best = closest(word, known);
    return best.empty() ? "" : std::format(". Did you mean \"{}\"?", best);
}

}  // namespace matrix
