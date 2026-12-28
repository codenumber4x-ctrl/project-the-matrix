// Finds the lines that differ between two texts, and puts them in place again.
#include <algorithm>
#include <format>

#include "core/commands/history.hpp"
#include "core/files/fingerprint.hpp"

namespace matrix {
namespace {

using Lines = std::vector<std::string_view>;

Lines split(std::string_view text) {
    Lines lines;
    while (!text.empty()) {
        const auto end = std::min(text.find('\n'), text.size() - 1) + 1;
        lines.push_back(text.substr(0, end));
        text.remove_prefix(end);
    }
    return lines;
}

std::string join(const Lines& lines, std::size_t begin, std::size_t end) {
    std::string text;
    for (std::size_t i = begin; i < end; ++i) text += lines[i];
    return text;
}

struct Pair {
    std::size_t a, b;
};

/// The lines that both have, by the method of Myers, https://doi.org/10.1007/BF01840446. Empty if the texts
/// differ in more than kMost lines, because the work grows with the square of that number.
std::vector<Pair> common(const Lines& a, const Lines& b, std::size_t begin, std::size_t end_a,
                         std::size_t end_b) {
    constexpr long kMost = 400;
    const long n = static_cast<long>(end_a - begin), m = static_cast<long>(end_b - begin);
    std::vector<std::vector<long>> rounds;
    std::vector<long> reached(2 * kMost + 3, 0);
    const auto at = [](long diagonal) { return static_cast<std::size_t>(diagonal + kMost + 1); };
    const auto same = [&](long x, long y) {
        return a[begin + static_cast<std::size_t>(x)] == b[begin + static_cast<std::size_t>(y)];
    };
    for (long d = 0; d <= std::min(kMost, n + m); ++d) {
        rounds.push_back(reached);
        for (long k = -d; k <= d; k += 2) {
            const bool down = k == -d || (k != d && reached[at(k - 1)] < reached[at(k + 1)]);
            long x = down ? reached[at(k + 1)] : reached[at(k - 1)] + 1;
            while (x < n && x - k < m && same(x, x - k)) ++x;
            reached[at(k)] = x;
            if (x < n || x - k < m) continue;
            // Found. Now back along the way that led here.
            std::vector<Pair> pairs;
            long y = x - k;
            for (long round = d; round >= 0; --round) {
                const auto& earlier = rounds[static_cast<std::size_t>(round)];
                const long here = x - y;
                const bool from_above =
                    here == -round || (here != round && earlier[at(here - 1)] < earlier[at(here + 1)]);
                const long last = from_above ? here + 1 : here - 1;
                const long last_x = round == 0 ? 0 : earlier[at(last)];
                const long last_y = round == 0 ? 0 : last_x - last;
                for (; x > last_x && y > last_y; --x, --y) {
                    pairs.push_back(
                        {begin + static_cast<std::size_t>(x - 1), begin + static_cast<std::size_t>(y - 1)});
                }
                x = last_x, y = last_y;
            }
            std::ranges::reverse(pairs);
            return pairs;
        }
    }
    return {};
}

std::vector<Hunk> differing(const std::string& before, const std::string& after) {
    const Lines a = split(before), b = split(after);
    std::size_t begin = 0;
    while (begin < std::min(a.size(), b.size()) && a[begin] == b[begin]) ++begin;
    std::size_t end_a = a.size(), end_b = b.size();
    while (end_a > begin && end_b > begin && a[end_a - 1] == b[end_b - 1]) --end_a, --end_b;

    std::vector<Hunk> hunks;
    std::size_t from_a = begin, from_b = begin;
    auto pairs = common(a, b, begin, end_a, end_b);
    pairs.push_back({end_a, end_b});
    for (const auto& [to_a, to_b] : pairs) {
        if (to_a > from_a || to_b > from_b) {
            hunks.push_back({from_a, join(a, from_a, to_a), join(b, from_b, to_b)});
        }
        from_a = to_a + 1, from_b = to_b + 1;
    }
    return hunks;
}

}  // namespace

Changes compare(const project::Texts& before, const project::Texts& after) {
    Changes changes;
    for (const auto& [name, text] : before) {
        const auto now = after.find(name);
        if (now == after.end()) {
            changes[name] = {true, false, {{0, text, ""}}};
        } else if (text != now->second) {
            changes[name] = {true, true, differing(text, now->second)};
        }
    }
    for (const auto& [name, text] : after) {
        if (!before.contains(name)) changes[name] = {false, true, {{0, "", text}}};
    }
    return changes;
}

std::map<std::string, std::string> fingerprints(const Changes& changes, const project::Texts& after) {
    std::map<std::string, std::string> result;
    for (const auto& [name, change] : changes) {
        result[name] = change.exists ? files::fingerprint_of(after.at(name)) : "";
    }
    return result;
}

Outcome<files::Written> apply(const Changes& changes, bool back, project::Texts& texts) {
    for (const auto& [name, change] : changes) {
        const Problem unexpected{"E-CONFIG", std::format("{} is not as the history expects it", name),
                                 "Change it by hand, or open an automatic save"};
        const bool exists_now = back ? change.exists : change.existed;
        const auto found = texts.find(name);
        if ((found != texts.end()) != exists_now) return unexpected;
        const std::string old = exists_now ? found->second : "";
        const Lines lines = split(old);
        std::string text;
        std::size_t line = 0;
        long shift = 0;  // lines that earlier hunks added
        for (const auto& hunk : change.hunks) {
            const std::string& expected = back ? hunk.after : hunk.before;
            const std::string& wanted = back ? hunk.before : hunk.after;
            const auto count = split(expected).size();
            const auto begin = static_cast<std::size_t>(static_cast<long>(hunk.line) + (back ? shift : 0));
            if (begin < line || begin + count > lines.size() ||
                join(lines, begin, begin + count) != expected) {
                return unexpected;
            }
            text += join(lines, line, begin) + wanted;
            line = begin + count;
            shift +=
                static_cast<long>(split(hunk.after).size()) - static_cast<long>(split(hunk.before).size());
        }
        text += join(lines, line, lines.size());
        if (back ? change.existed : change.exists) {
            texts[name] = std::move(text);
        } else {
            texts.erase(name);
        }
    }
    return files::Written{};
}

}  // namespace matrix
