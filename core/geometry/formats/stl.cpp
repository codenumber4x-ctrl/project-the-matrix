#include <array>
#include <cstring>

#include "core/geometry/formats/formats.hpp"
#include "core/geometry/formats/text.hpp"
#include "core/geometry/formats/welder.hpp"

namespace matrix::geometry::formats {
namespace {

constexpr std::size_t kHeader = 84;  // 80 bytes of text and a count
constexpr std::size_t kRecord = 50;  // normal, three corners, two spare bytes

Outcome<Surface> read_binary(std::string_view data, const std::string& file) {
    Surface surface;
    Welder welder;
    for (std::size_t at = kHeader; at < data.size(); at += kRecord) {
        std::array<float, 9> corners{};
        std::memcpy(corners.data(), data.data() + at + 12, sizeof corners);
        Triangle triangle{};
        for (std::size_t c = 0; c < 3; ++c) {
            const Point p{{corners[3 * c], corners[3 * c + 1], corners[3 * c + 2]}};
            if (!finite(p)) return damaged(file, "a corner is not a number");
            triangle[c] = welder.add(p);
        }
        surface.triangles.push_back(triangle);
    }
    surface.points = welder.take();
    return surface;
}

Outcome<Surface> read_text(std::string_view data, const std::string& file) {
    Surface surface;
    Welder welder;
    std::vector<std::int32_t> corners;
    const auto broken = damaged(file, "a triangle is not complete");
    bool ended = false;  // without its last line, the file was cut short
    while (auto line = next_line(data)) {
        const auto word = next_word(*line);
        ended = ended || word == "endsolid";
        if (word == "vertex") {
            Point p{};
            if (!read_point(*line, p)) return broken;
            corners.push_back(welder.add(p));
        } else if (word == "endfacet") {
            if (corners.size() != 3) return broken;
            surface.triangles.push_back({corners[0], corners[1], corners[2]});
            corners.clear();
        }
    }
    if (!ended || !corners.empty()) return broken;
    surface.points = welder.take();
    return surface;
}

}  // namespace

Outcome<Surface> read_stl(std::string_view data, const std::string& file) {
    // Some binary files also start with "solid", so the size decides.
    if (data.size() >= kHeader) {
        std::uint32_t count = 0;
        std::memcpy(&count, data.data() + 80, sizeof count);
        if (data.size() == kHeader + kRecord * std::size_t{count}) return read_binary(data, file);
    }
    if (data.starts_with("solid")) return read_text(data, file);
    return damaged(file, "its size does not fit its number of triangles");
}

std::string write_stl(const Surface& surface) {
    std::string data(kHeader + kRecord * surface.triangles.size(), '\0');
    const auto count = static_cast<std::uint32_t>(surface.triangles.size());
    std::memcpy(data.data() + 80, &count, sizeof count);
    std::size_t at = kHeader + 12;
    for (const auto& triangle : surface.triangles) {
        std::array<float, 9> corners{};
        for (std::size_t c = 0; c < 9; ++c) {
            corners[c] = static_cast<float>(surface.points[static_cast<std::size_t>(triangle[c / 3])][c % 3]);
        }
        std::memcpy(data.data() + at, corners.data(), sizeof corners);
        at += kRecord;
    }
    return data;
}

}  // namespace matrix::geometry::formats
