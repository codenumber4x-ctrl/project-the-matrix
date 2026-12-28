#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>

#include "core/geometry/formats/formats.hpp"
#include "core/geometry/formats/text.hpp"
#include "core/geometry/formats/vtk_cells.hpp"

namespace matrix::geometry::formats {
namespace {

class Reader {
  public:
    Reader(std::string_view data, const std::string& file) : rest_(data), file_(file) {}

    Outcome<RawMesh> read() {
        const auto first = next_line(rest_);
        next_line(rest_);  // a title
        const auto coding = trim(next_line(rest_).value_or(""));
        if (!first || !first->starts_with("# vtk DataFile") || (coding != "ASCII" && coding != "BINARY")) {
            return damaged(file_, "it is not a VTK file");
        }
        binary_ = coding == "BINARY";
        const auto set = next_word(rest_), kind = next_word(rest_);
        if (set != "DATASET" || (kind != "UNSTRUCTURED_GRID" && kind != "POLYDATA")) {
            return Problem{"E-READ", std::format("{} holds {}, which cannot be used yet", file_, kind),
                           "Save it as an unstructured grid"};
        }
        for (auto word = next_word(rest_); !word.empty(); word = next_word(rest_)) {
            if (!section(word))
                return damaged(file_, std::format("its part {} is damaged, or unknown here", word));
        }
        if (piece_.points.empty() || piece_.ends.size() != piece_.kinds.size()) {
            return damaged(file_, "it ends too early");
        }
        RawMesh raw;
        if (const auto problem = add_piece(raw, piece_, file_)) return *problem;
        return raw;
    }

  private:
    bool section(std::string_view word) {
        std::size_t count = 0;
        const auto read_count = [&] { return read_number(next_word(rest_), count); };
        if (word == "POINTS") {
            return read_count() && count < kMost && read_array(next_word(rest_), 3 * count, piece_.points);
        }
        if (word == "CELLS" || word == "POLYGONS") {
            if (!read_corners()) return false;
            if (word == "POLYGONS") piece_.kinds.assign(piece_.ends.size(), kVtkPolygon);
            return true;
        }
        if (word == "CELL_TYPES") return read_count() && read_array("int", count, piece_.kinds);
        if (word == "CELL_DATA" || word == "POINT_DATA") {
            on_points_ = word == "POINT_DATA";
            return read_number(next_word(rest_), rows_);
        }
        if (word == "FIELD") {
            next_word(rest_);
            if (!read_count()) return false;
            for (; count > 0; --count) {
                VtkArray array;
                array.name = plain(next_word(rest_));
                if (array.name == "METADATA") {
                    skip_notes();
                    array.name = plain(next_word(rest_));
                }
                std::size_t rows = 0;
                if (!read_number(next_word(rest_), array.width) || !read_number(next_word(rest_), rows) ||
                    array.width > kMost || rows > kMost) {
                    return false;
                }
                if (!read_values(array, next_word(rest_), rows)) return false;
            }
            return true;
        }
        if (word == "SCALARS") {
            VtkArray array;
            array.name = plain(next_word(rest_));
            const auto type = next_word(rest_);
            auto line = next_line(rest_).value_or("");
            if (const auto width = next_word(line); !width.empty() && !read_number(width, array.width)) {
                return false;
            }
            const auto table = next_line(rest_).value_or("");
            return table.starts_with("LOOKUP_TABLE") && array.width < 5 && read_values(array, type, rows_);
        }
        if (word == "VECTORS" || word == "NORMALS" || word == "TENSORS") {
            VtkArray array;
            array.name = plain(next_word(rest_));
            array.width = word == "TENSORS" ? 9 : 3;
            return read_values(array, next_word(rest_), rows_);
        }
        if (word == "METADATA") {
            skip_notes();
            return true;
        }
        return false;  // the length of an unknown part is unknown too
    }

    /// Names of parts of vectors and the like, up to an empty line.
    void skip_notes() {
        next_line(rest_);
        while (const auto line = next_line(rest_)) {
            if (trim(*line).empty()) return;
        }
    }

    /// Before version 5 each cell starts with its number of corners. Later there are two lists.
    bool read_corners() {
        std::size_t count = 0, size = 0;
        if (!read_number(next_word(rest_), count) || !read_number(next_word(rest_), size)) return false;
        if (count > kMost || size > 8 * kMost) return false;
        auto ahead = rest_;
        if (next_word(ahead) == "OFFSETS") {
            next_word(rest_);
            std::vector<double> ends;
            if (!read_array(next_word(rest_), count, ends) || ends.empty() || ends.front() != 0.0)
                return false;
            piece_.ends.assign(ends.begin() + 1, ends.end());
            return next_word(rest_) == "CONNECTIVITY" && read_array(next_word(rest_), size, piece_.corners);
        }
        std::vector<double> list;
        if (!read_array("int", size, list)) return false;
        std::size_t at = 0;
        for (std::size_t i = 0; i < count; ++i) {
            if (at >= list.size() ||
                !(list[at] >= 0.0 && list[at] <= static_cast<double>(list.size() - at - 1))) {
                return false;
            }
            const auto corners = static_cast<std::size_t>(list[at]);
            for (std::size_t c = 1; c <= corners; ++c) piece_.corners.push_back(list[at + c]);
            piece_.ends.push_back(static_cast<double>(piece_.corners.size()));
            at += corners + 1;
        }
        return at == list.size();
    }

    bool read_values(VtkArray& array, std::string_view type, std::size_t rows) {
        array.whole = type != "float" && type != "double";
        if (!read_array(type, array.width * rows, array.values)) return false;
        (on_points_ ? piece_.on_points : piece_.on_cells).push_back(std::move(array));
        return true;
    }

    template <class T>
    bool read_binary(std::size_t count, std::vector<double>& values) {
        if (rest_.size() / sizeof(T) < count) return false;
        values.reserve(count);
        for (std::size_t i = 0; i < count; ++i) {  // the highest byte comes first
            std::array<char, sizeof(T)> bytes{};
            std::copy_n(rest_.data() + i * sizeof(T), sizeof(T), bytes.rbegin());
            T value{};
            std::memcpy(&value, bytes.data(), sizeof(T));
            values.push_back(static_cast<double>(value));
        }
        rest_.remove_prefix(count * sizeof(T));
        return true;
    }

    bool read_array(std::string_view type, std::size_t count, std::vector<double>& values) {
        if (!binary_) {
            values.reserve(std::min(count, rest_.size()));
            for (std::size_t i = 0; i < count; ++i) {
                if (!read_number(next_word(rest_), values.emplace_back())) return false;
            }
            return true;
        }
        next_line(rest_);
        if (type == "double") return read_binary<double>(count, values);
        if (type == "float") return read_binary<float>(count, values);
        if (type == "int") return read_binary<std::int32_t>(count, values);
        if (type == "unsigned_int") return read_binary<std::uint32_t>(count, values);
        if (type == "vtktypeint64" || type == "vtkIdType") return read_binary<std::int64_t>(count, values);
        if (type == "long") return read_binary<std::int64_t>(count, values);
        if (type == "short") return read_binary<std::int16_t>(count, values);
        if (type == "unsigned_short") return read_binary<std::uint16_t>(count, values);
        if (type == "char") return read_binary<std::int8_t>(count, values);
        if (type == "unsigned_char") return read_binary<std::uint8_t>(count, values);
        return false;
    }

    /// VTK writes a space in a name as %20.
    static std::string plain(std::string_view name) {
        std::string result;
        while (!name.empty()) {
            unsigned code = 0;
            const bool coded =
                name.front() == '%' && name.size() > 2 &&
                std::from_chars(name.data() + 1, name.data() + 3, code, 16).ptr == name.data() + 3;
            result += coded ? static_cast<char>(code) : name.front();
            name.remove_prefix(coded ? 3 : 1);
        }
        return result;
    }

    static constexpr std::size_t kMost = std::size_t{1} << 40U;
    std::string_view rest_;
    const std::string& file_;
    bool binary_ = false, on_points_ = false;
    std::size_t rows_ = 0;
    VtkPiece piece_;
};

template <class T>
void add_binary(std::string& text, T value) {
    std::array<char, sizeof(T)> bytes{};
    std::memcpy(bytes.data(), &value, sizeof(T));
    text.append(bytes.rbegin(), bytes.rend());
}

std::string coded(std::string_view name) {
    std::string result;
    for (const char c : name) {
        const bool plain = std::isgraph(static_cast<unsigned char>(c)) != 0 && c != '%' && c != '"';
        result += plain ? std::string(1, c) : std::format("%{:02X}", static_cast<unsigned char>(c));
    }
    return result;
}

}  // namespace

Outcome<RawMesh> read_vtk(std::string_view data, const std::string& file) {
    return Reader(data, file).read();
}

std::string write_vtk(const Mesh& mesh, std::string_view note) {
    std::size_t cells = mesh.tets.size(), numbers = 5 * mesh.tets.size();
    for (const auto& region : mesh.regions) {
        cells += region.faces.size();
        numbers += 4 * region.faces.size();
    }
    std::string text =
        std::format("# vtk DataFile Version 3.0\n{}\nBINARY\nDATASET UNSTRUCTURED_GRID\n", note);
    text += std::format("POINTS {} double\n", mesh.points.size());
    for (const auto& p : mesh.points) {
        for (const double x : p) add_binary(text, x);
    }
    text += std::format("\nCELLS {} {}\n", cells, numbers);
    const auto add_cell = [&](const auto& corners) {
        add_binary(text, static_cast<std::int32_t>(corners.size()));
        for (const auto corner : corners) add_binary(text, corner);
    };
    for (const auto& t : mesh.tets) add_cell(t);
    for (const auto& region : mesh.regions) {
        for (const auto& face : region.faces) add_cell(face);
    }
    text += std::format("\nCELL_TYPES {}\n", cells);
    for (std::size_t i = 0; i < cells; ++i) add_binary(text, i < mesh.tets.size() ? kVtkTet : kVtkTriangle);

    // One row of 0 and 1 for each region, on points and on cells.
    std::array<std::string, 2> rows;
    std::array<std::size_t, 2> counts{};
    std::size_t first_face = mesh.tets.size();
    for (const auto& region : mesh.regions) {
        std::string on_points(mesh.points.size(), '\0'), on_cells(cells, '\0');
        for (const auto point : region.points) on_points[static_cast<std::size_t>(point)] = 1;
        for (const auto tet : region.tets) on_cells[static_cast<std::size_t>(tet)] = 1;
        std::fill_n(on_cells.begin() + static_cast<std::ptrdiff_t>(first_face), region.faces.size(), '\1');
        first_face += region.faces.size();
        for (std::size_t k = 0; k < 2; ++k) {
            const auto& row = k == 0 ? on_points : on_cells;
            if (row.find('\1') == std::string::npos) continue;
            rows[k] +=
                std::format("{}{} 1 {} unsigned_char\n{}\n", kRegion, coded(region.name), row.size(), row);
            ++counts[k];
        }
    }
    if (counts[0] > 0) {
        text += std::format("\nPOINT_DATA {}\nFIELD regions {}\n{}", mesh.points.size(), counts[0], rows[0]);
    }
    if (counts[1] > 0) text += std::format("\nCELL_DATA {}\nFIELD regions {}\n{}", cells, counts[1], rows[1]);
    return text + "\n";
}

}  // namespace matrix::geometry::formats
