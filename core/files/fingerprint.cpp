// SHA-256 as in FIPS 180-4, https://doi.org/10.6028/NIST.FIPS.180-4
#include "core/files/fingerprint.hpp"

#include <algorithm>
#include <bit>
#include <format>
#include <fstream>
#include <vector>

namespace matrix::files {
namespace {

constexpr std::array<std::uint32_t, 64> kRound = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};

class Sha256 {
  public:
    /// All calls but the last need a whole number of blocks of 64 bytes.
    void add(std::string_view data) {
        length_ += data.size();
        for (; data.size() >= 64; data.remove_prefix(64)) add_block(data.data());
        rest_ = data;
    }

    std::string finish() {
        std::string end(rest_);
        end += '\x80';
        end.resize(end.size() + (120 - end.size() % 64) % 64, '\0');
        for (int shift = 56; shift >= 0; shift -= 8) end += static_cast<char>((length_ * 8) >> shift);
        for (std::size_t i = 0; i < end.size(); i += 64) add_block(end.data() + i);
        std::string text;
        for (const auto word : state_) text += std::format("{:08x}", word);
        return text;
    }

  private:
    void add_block(const char* block) {
        std::array<std::uint32_t, 64> w{};
        for (std::size_t i = 0; i < 64; ++i) {
            w[i / 4] |= std::uint32_t{static_cast<unsigned char>(block[i])} << (24 - 8 * (i % 4));
        }
        for (std::size_t i = 16; i < 64; ++i) {
            const auto a = w[i - 15], b = w[i - 2];
            w[i] = w[i - 16] + (std::rotr(a, 7) ^ std::rotr(a, 18) ^ (a >> 3)) + w[i - 7] +
                   (std::rotr(b, 17) ^ std::rotr(b, 19) ^ (b >> 10));
        }
        auto [a, b, c, d, e, f, g, h] = state_;
        for (std::size_t i = 0; i < 64; ++i) {
            const auto one = h + (std::rotr(e, 6) ^ std::rotr(e, 11) ^ std::rotr(e, 25)) +
                             ((e & f) ^ (~e & g)) + kRound[i] + w[i];
            const auto two =
                (std::rotr(a, 2) ^ std::rotr(a, 13) ^ std::rotr(a, 22)) + ((a & b) ^ (a & c) ^ (b & c));
            h = g, g = f, f = e, e = d + one, d = c, c = b, b = a, a = one + two;
        }
        const std::array<std::uint32_t, 8> add{a, b, c, d, e, f, g, h};
        std::ranges::transform(state_, add, state_.begin(), std::plus{});
    }

    std::array<std::uint32_t, 8> state_{0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
                                        0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    std::uint64_t length_ = 0;
    std::string_view rest_;
};

}  // namespace

std::string fingerprint_of(std::string_view data) {
    Sha256 sum;
    sum.add(data);
    return sum.finish();
}

Outcome<std::string> fingerprint(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    const Problem unreadable{"E-READ", std::format("{} cannot be read", path.string()),
                             "Check the name and the folder"};
    if (!file || std::filesystem::is_directory(path)) return unreadable;
    Sha256 sum;
    std::vector<char> piece(1 << 20);
    while (file) {
        file.read(piece.data(), static_cast<std::streamsize>(piece.size()));
        sum.add({piece.data(), static_cast<std::size_t>(file.gcount())});
    }
    if (file.bad()) return unreadable;
    return sum.finish();
}

}  // namespace matrix::files
