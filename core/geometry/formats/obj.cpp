#include "core/geometry/formats/formats.hpp"
#include "core/geometry/formats/text.hpp"
#include "core/geometry/formats/welder.hpp"

namespace matrix::geometry::formats {

Outcome<Surface> read_obj(std::string_view data, const std::string& file) {
    std::vector<Point> listed;
    Surface surface;
    Welder welder;
    std::vector<std::int32_t> corners;
    const auto broken = damaged(file, "a line is damaged, or names a point that does not exist");
    while (auto line = next_line(data)) {
        const auto word = next_word(*line);
        if (word == "v") {
            Point p{};
            if (!read_point(*line, p)) return broken;
            listed.push_back(p);
        } else if (word == "f") {
            corners.clear();
            for (auto corner = next_word(*line); !corner.empty(); corner = next_word(*line)) {
                long long number = 0;
                if (!read_number(corner.substr(0, corner.find('/')), number)) return broken;
                const auto count = static_cast<long long>(listed.size());
                if (number < 0) number += count + 1;  // counted back from the last point
                if (number < 1 || number > count) return broken;
                corners.push_back(welder.add(listed[static_cast<std::size_t>(number - 1)]));
            }
            if (corners.size() < 3) return broken;
            for (std::size_t c = 2; c < corners.size(); ++c) {
                surface.triangles.push_back({corners[0], corners[c - 1], corners[c]});
            }
        }
    }
    surface.points = welder.take();
    return surface;
}

std::string write_obj(const Surface& surface, std::string_view note) {
    std::string text = std::format("# {}\n", note);
    for (const auto& p : surface.points) text += std::format("v {} {} {}\n", p[0], p[1], p[2]);
    for (const auto& t : surface.triangles) {
        text += std::format("f {} {} {}\n", t[0] + 1, t[1] + 1, t[2] + 1);
    }
    return text;
}

}  // namespace matrix::geometry::formats
