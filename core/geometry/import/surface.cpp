#include "core/geometry/import/surface.hpp"

#include <algorithm>
#include <charconv>
#include <cstring>
#include <format>
#include <limits>
#include <unordered_map>

namespace matrix::geometry {
namespace {

constexpr std::size_t kHeader = 84;  // 80 bytes of text and a count
constexpr std::size_t kRecord = 50;  // normal, three corners, two spare bytes

Problem damaged(const std::filesystem::path& path, std::string_view reason) {
    return {"E-READ", std::format("{} cannot be read: {}", path.filename().string(), reason),
            "Export the file again from the program that made it"};
}

struct PointHash {
    std::size_t operator()(const Point& p) const {
        std::size_t seed = 0;
        for (const double x : p) seed = seed * 1000003U ^ std::hash<double>{}(x);
        return seed;
    }
};

/// Gives corners at the same place one number.
class Welder {
  public:
    std::int32_t add(Point p) {
        for (double& x : p) x += 0.0;  // -0 and 0 are the same place
        const auto [place, fresh] = numbers_.try_emplace(p, static_cast<std::int32_t>(points_.size()));
        if (fresh) points_.push_back(p);
        return place->second;
    }
    std::vector<Point> take() { return std::move(points_); }

  private:
    std::unordered_map<Point, std::int32_t, PointHash> numbers_;
    std::vector<Point> points_;
};

bool finite(const Point& p) {
    return std::ranges::all_of(p, [](double x) { return std::isfinite(x); });
}

std::string_view next_word(std::string_view& text) {
    const auto start = text.find_first_not_of(" \t\r");
    if (start == std::string_view::npos) return text = {};
    text.remove_prefix(start);
    const auto word = text.substr(0, text.find_first_of(" \t\r"));
    text.remove_prefix(word.size());
    return word;
}

bool read_number(std::string_view word, auto& number) {
    if (word.starts_with('+') && !word.starts_with("+-")) word.remove_prefix(1);
    const auto [stop, error] = std::from_chars(word.data(), word.data() + word.size(), number);
    return error == std::errc{} && stop == word.data() + word.size();
}

bool read_point(std::string_view& line, Point& p) {
    return std::ranges::all_of(p, [&](double& x) { return read_number(next_word(line), x); }) && finite(p);
}

template <class Use>
bool each_line(std::string_view data, Use use) {
    while (!data.empty()) {
        const auto end = std::min(data.find('\n'), data.size());
        if (!use(data.substr(0, end))) return false;
        data.remove_prefix(std::min(end + 1, data.size()));
    }
    return true;
}

Outcome<Surface> read_binary_stl(const std::filesystem::path& path, std::string_view data) {
    Surface surface;
    Welder welder;
    for (std::size_t at = kHeader; at < data.size(); at += kRecord) {
        std::array<float, 9> corners{};
        std::memcpy(corners.data(), data.data() + at + 12, sizeof corners);
        Triangle triangle{};
        for (std::size_t c = 0; c < 3; ++c) {
            const Point p{corners[3 * c], corners[3 * c + 1], corners[3 * c + 2]};
            if (!finite(p)) return damaged(path, "a corner is not a number");
            triangle[c] = welder.add(p);
        }
        surface.triangles.push_back(triangle);
    }
    surface.points = welder.take();
    return surface;
}

Outcome<Surface> read_text_stl(const std::filesystem::path& path, std::string_view data) {
    Surface surface;
    Welder welder;
    std::vector<std::int32_t> corners;
    bool ended = false;  // without its last line, the file was cut short
    const bool good = each_line(data, [&](std::string_view line) {
        const auto word = next_word(line);
        ended = ended || word == "endsolid";
        if (word == "vertex") {
            Point p{};
            if (!read_point(line, p)) return false;
            corners.push_back(welder.add(p));
        } else if (word == "endfacet") {
            if (corners.size() != 3) return false;
            surface.triangles.push_back({corners[0], corners[1], corners[2]});
            corners.clear();
        }
        return true;
    });
    if (!good || !ended || !corners.empty()) return damaged(path, "a triangle is not complete");
    surface.points = welder.take();
    return surface;
}

Outcome<Surface> read_obj(const std::filesystem::path& path, std::string_view data) {
    std::vector<Point> listed;
    Surface surface;
    Welder welder;
    std::vector<std::int32_t> corners;
    const bool good = each_line(data, [&](std::string_view line) {
        const auto word = next_word(line);
        if (word == "v") {
            Point p{};
            if (!read_point(line, p)) return false;
            listed.push_back(p);
        } else if (word == "f") {
            corners.clear();
            for (auto corner = next_word(line); !corner.empty(); corner = next_word(line)) {
                long long number = 0;
                if (!read_number(corner.substr(0, corner.find('/')), number)) return false;
                const auto count = static_cast<long long>(listed.size());
                if (number < 0) number += count + 1;  // counted back from the last point
                if (number < 1 || number > count) return false;
                corners.push_back(welder.add(listed[static_cast<std::size_t>(number - 1)]));
            }
            if (corners.size() < 3) return false;
            for (std::size_t c = 2; c < corners.size(); ++c) {
                surface.triangles.push_back({corners[0], corners[c - 1], corners[c]});
            }
        }
        return true;
    });
    if (!good) return damaged(path, "a line is damaged, or names a point that does not exist");
    surface.points = welder.take();
    return surface;
}

Outcome<Surface> read_any(const std::filesystem::path& path, std::string_view data) {
    auto ending = path.extension().string();
    std::ranges::transform(ending, ending.begin(),
                           [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (ending == ".obj") return read_obj(path, data);
    if (ending != ".stl") return damaged(path, "only STL and OBJ can be read so far");
    // Some binary files also start with "solid", so the size decides.
    if (data.size() >= kHeader) {
        std::uint32_t count = 0;
        std::memcpy(&count, data.data() + 80, sizeof count);
        if (data.size() == kHeader + kRecord * std::size_t{count}) return read_binary_stl(path, data);
    }
    if (data.starts_with("solid")) return read_text_stl(path, data);
    return damaged(path, "its size does not fit its number of triangles");
}

}  // namespace

Outcome<Surface> read_surface(const std::filesystem::path& path, const std::optional<units::Unit>& unit) {
    if (!unit) {
        return Problem{"E-UNIT", std::format("{} does not say its unit", path.filename().string()),
                       "Say whether it is in mm, cm, m, or inch"};
    }
    if (unit->dimension != units::kLength) {
        return Problem{"E-UNIT", std::format("{} is not a length", unit->text), "Use mm, cm, m, or inch"};
    }
    const auto data = files::read_all(path);
    if (!data) return data.problem();
    auto surface = read_any(path, data.value());
    if (!surface) return surface;
    if (surface.value().triangles.empty()) return damaged(path, "it holds no triangles");
    if (surface.value().points.size() > std::size_t{std::numeric_limits<std::int32_t>::max()}) {
        return damaged(path, "it has too many points");
    }
    for (auto& p : surface.value().points) p = unit->factor * p;
    return surface;
}

Outcome<files::Written> write_surface(const std::filesystem::path& path, const Surface& surface) {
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
    return files::write_safely(path, data);
}

}  // namespace matrix::geometry
