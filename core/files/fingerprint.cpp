#include "core/files/fingerprint.hpp"

#include <array>
#include <bit>
#include <cstdint>
#include <format>

#include "core/files/atomic_write.hpp"

namespace matrix::files {
namespace {

/// The first 32 bits after the point of a root of the first primes, as the standard (FIPS 180-4) asks.
template <std::size_t Count>
constexpr std::array<std::uint32_t, Count> root_bits(int root) {
    std::array<std::uint32_t, Count> bits{};
    std::size_t found = 0;
    for (std::uint64_t n = 2; found < Count; ++n) {
        bool prime = true;
        for (std::uint64_t d = 2; d * d <= n; ++d) prime = prime && n % d != 0;
        if (!prime) continue;
        // The largest x with x^root <= n * 2^(32 root), in whole numbers so that no digit is lost.
        std::uint64_t low = 0, high = std::uint64_t{1} << 37U;
        while (high - low > 1) {
            const auto middle = (low + high) / 2;
            __extension__ using Wide = unsigned __int128;
            const Wide power = root == 2 ? Wide{middle} * middle : Wide{middle} * middle * middle;
            const bool fits = power <= Wide{n} << 32U * static_cast<unsigned>(root);
            (fits ? low : high) = middle;
        }
        bits[found++] = static_cast<std::uint32_t>(low);
    }
    return bits;
}

}  // namespace

std::string fingerprint_of(std::string_view data) {
    static const auto start = root_bits<8>(2);
    static const auto keys = root_bits<64>(3);
    auto state = start;
    std::string text(data);
    text += '\x80';
    text.resize((text.size() + 8 + 63) / 64 * 64, '\0');
    const std::uint64_t bits = data.size() * 8;
    for (std::size_t i = 0; i < 8; ++i)
        text[text.size() - 1 - i] = static_cast<char>(bits >> (8 * i) & 0xFFU);

    for (std::size_t block = 0; block < text.size(); block += 64) {
        std::array<std::uint32_t, 64> w{};
        for (std::size_t i = 0; i < 64; ++i) {
            w[i / 4] = w[i / 4] << 8U | static_cast<unsigned char>(text[block + i]);
        }
        for (std::size_t i = 16; i < 64; ++i) {
            const auto s0 = std::rotr(w[i - 15], 7) ^ std::rotr(w[i - 15], 18) ^ w[i - 15] >> 3U;
            const auto s1 = std::rotr(w[i - 2], 17) ^ std::rotr(w[i - 2], 19) ^ w[i - 2] >> 10U;
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }
        auto [a, b, c, d, e, f, g, h] = state;
        for (std::size_t i = 0; i < 64; ++i) {
            const auto s1 = std::rotr(e, 6) ^ std::rotr(e, 11) ^ std::rotr(e, 25);
            const auto t1 = h + s1 + ((e & f) ^ (~e & g)) + keys[i] + w[i];
            const auto s0 = std::rotr(a, 2) ^ std::rotr(a, 13) ^ std::rotr(a, 22);
            const auto t2 = s0 + ((a & b) ^ (a & c) ^ (b & c));
            h = g, g = f, f = e, e = d + t1, d = c, c = b, b = a, a = t1 + t2;
        }
        const std::array<std::uint32_t, 8> added{a, b, c, d, e, f, g, h};
        for (std::size_t i = 0; i < 8; ++i) state[i] += added[i];
    }
    std::string result;
    for (const auto part : state) result += std::format("{:08x}", part);
    return result;
}

Outcome<std::string> fingerprint(const std::filesystem::path& path) {
    const auto data = read_all(path);
    if (!data) return data.problem();
    return fingerprint_of(data.value());
}

}  // namespace matrix::files
