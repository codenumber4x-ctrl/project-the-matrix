#include <array>
#include <cstdint>
#include <cstring>

#include "core/geometry/formats/formats.hpp"
#include "core/geometry/formats/text.hpp"
#include "core/geometry/formats/welder.hpp"

namespace matrix::geometry::formats {
namespace {

struct Property {
    std::string name;
    std::string type;
    std::string count_type;  ///< filled in for a list
};
struct Element {
    std::string name;
    std::size_t count = 0;
    std::vector<Property> properties;
};

class Reader {
  public:
    Reader(std::string_view data, const std::string& file) : rest_(data), file_(file) {}

    Outcome<Surface> read() {
        std::vector<Element> elements;
        if (!header(elements)) return damaged(file_, "its first lines are not complete");
        std::vector<Point> listed;
        Surface surface;
        Welder welder;
        for (const auto& element : elements) {
            if (element.name == "tristrips") {
                return Problem{"E-READ", std::format("{} holds strips of triangles", file_),
                               "Save it with single triangles"};
            }
            for (std::size_t i = 0; i < element.count; ++i) {
                Point p{};
                std::vector<double> corners;
                for (const auto& property : element.properties) {
                    std::vector<double> values;
                    if (!read_property(property, values)) return damaged(file_, "it ends too early");
                    if (element.name == "vertex") {
                        for (std::size_t x = 0; x < 3; ++x) {
                            if (property.name == std::string_view("xyz").substr(x, 1)) p[x] = values.at(0);
                        }
                    } else if (property.name == "vertex_indices" || property.name == "vertex_index") {
                        corners = std::move(values);
                    }
                }
                if (element.name == "vertex") {
                    if (!finite(p)) return damaged(file_, "a corner is not a number");
                    listed.push_back(p);
                } else if (element.name == "face") {
                    if (corners.size() < 3) return damaged(file_, "a face has fewer than three corners");
                    std::vector<std::int32_t> numbers;
                    for (const double corner : corners) {
                        if (!(corner >= 0.0 && corner < static_cast<double>(listed.size()))) {
                            return damaged(file_, "a face names a point that does not exist");
                        }
                        numbers.push_back(welder.add(listed[static_cast<std::size_t>(corner)]));
                    }
                    for (std::size_t c = 2; c < numbers.size(); ++c) {
                        surface.triangles.push_back({numbers[0], numbers[c - 1], numbers[c]});
                    }
                }
            }
        }
        surface.points = welder.take();
        return surface;
    }

  private:
    bool header(std::vector<Element>& elements) {
        if (trim(next_line(rest_).value_or("")) != "ply") return false;
        while (auto line = next_line(rest_)) {
            const auto word = next_word(*line);
            if (word == "end_header") return !format_.empty();
            if (word == "format") {
                format_ = next_word(*line);
                if (format_ != "ascii" && !format_.starts_with("binary_")) return false;
            } else if (word == "element") {
                auto& element = elements.emplace_back();
                element.name = next_word(*line);
                if (!read_number(next_word(*line), element.count)) return false;
            } else if (word == "property") {
                if (elements.empty()) return false;
                Property property;
                property.type = next_word(*line);
                if (property.type == "list") {
                    property.count_type = next_word(*line);
                    property.type = next_word(*line);
                }
                property.name = next_word(*line);
                elements.back().properties.push_back(property);
            }
        }
        return false;
    }

    bool read_property(const Property& property, std::vector<double>& values) {
        double count = 1.0;
        if (!property.count_type.empty() && !value(property.count_type, count)) return false;
        if (!(count >= 0.0 && count <= static_cast<double>(rest_.size()))) return false;
        values.resize(static_cast<std::size_t>(count));
        return std::ranges::all_of(values, [&](double& x) { return value(property.type, x); });
    }

    bool value(const std::string& type, double& number) {
        if (format_ == "ascii") return read_number(next_word(rest_), number);
        if (type == "double" || type == "float64") return take<double>(number);
        if (type == "float" || type == "float32") return take<float>(number);
        if (type == "int" || type == "int32") return take<std::int32_t>(number);
        if (type == "uint" || type == "uint32") return take<std::uint32_t>(number);
        if (type == "short" || type == "int16") return take<std::int16_t>(number);
        if (type == "ushort" || type == "uint16") return take<std::uint16_t>(number);
        if (type == "char" || type == "int8") return take<std::int8_t>(number);
        if (type == "uchar" || type == "uint8") return take<std::uint8_t>(number);
        return false;
    }

    template <class T>
    bool take(double& number) {
        if (rest_.size() < sizeof(T)) return false;
        std::array<char, sizeof(T)> bytes{};
        std::copy_n(rest_.begin(), sizeof(T), bytes.begin());
        if (format_ == "binary_big_endian") std::ranges::reverse(bytes);
        T value{};
        std::memcpy(&value, bytes.data(), sizeof(T));
        number = static_cast<double>(value);
        rest_.remove_prefix(sizeof(T));
        return true;
    }

    std::string_view rest_;
    const std::string& file_;
    std::string format_;
};

}  // namespace

Outcome<Surface> read_ply(std::string_view data, const std::string& file) {
    return Reader(data, file).read();
}

std::string write_ply(const Surface& surface, std::string_view note) {
    std::string data = std::format(
        "ply\nformat binary_little_endian 1.0\ncomment {}\nelement vertex {}\nproperty double x\n"
        "property double y\nproperty double z\nelement face {}\nproperty list uchar int vertex_indices\n"
        "end_header\n",
        note, surface.points.size(), surface.triangles.size());
    const auto add = [&](const auto& value) {
        data.append(reinterpret_cast<const char*>(&value), sizeof value);
    };
    for (const auto& p : surface.points) add(p);
    for (const auto& t : surface.triangles) {
        data += '\3';
        add(t);
    }
    return data;
}

}  // namespace matrix::geometry::formats
