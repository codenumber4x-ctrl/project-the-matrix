#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <set>

#ifdef MATRIX_ZLIB
#include <zlib.h>
#endif

#include "core/geometry/formats/formats.hpp"
#include "core/geometry/formats/text.hpp"
#include "core/geometry/formats/vtk_cells.hpp"
#include "core/geometry/formats/xml.hpp"

namespace matrix::geometry::formats {
namespace {

#ifdef MATRIX_ZLIB
const std::set<std::string> kCanUnpack{"vtkZLibDataCompressor"};
#else
const std::set<std::string> kCanUnpack{};
#endif

/// Undoes base64. Nothing if a letter is wrong.
std::optional<std::string> from_base64(std::string_view text) {
    constexpr std::string_view letters = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string bytes;
    std::uint32_t bits = 0;
    int count = 0;
    for (const char c : text) {
        if (c == '=') break;
        const auto value = letters.find(c);
        if (value == std::string_view::npos) return std::nullopt;
        bits = (bits << 6U | static_cast<std::uint32_t>(value)) & 0xFFFFFFU;
        if ((count += 6) >= 8) bytes += static_cast<char>(bits >> (count -= 8) & 0xFFU);
    }
    return bytes;
}

template <class T>
void add_numbers(std::string_view bytes, bool swap, std::vector<double>& values) {
    for (std::size_t at = 0; at + sizeof(T) <= bytes.size(); at += sizeof(T)) {
        std::array<char, sizeof(T)> raw{};
        std::copy_n(bytes.data() + at, sizeof(T), raw.begin());
        if (swap) std::ranges::reverse(raw);
        T value{};
        std::memcpy(&value, raw.data(), sizeof(T));
        values.push_back(static_cast<double>(value));
    }
}

class Reader {
  public:
    Reader(std::string_view data, const std::string& file) : data_(data), file_(file) {}

    Outcome<RawMesh> read() {
        const auto root = parse_xml(data_);
        if (!root || root->name != "VTKFile") return damaged(file_, "it is not a complete VTK file");
        const auto kind = root->attribute("type");
        const auto* grid = root->child(kind);
        if ((kind != "UnstructuredGrid" && kind != "PolyData") || grid == nullptr) {
            return Problem{"E-READ", std::format("{} holds a {}, which cannot be used yet", file_, kind),
                           "Save it as an unstructured grid (.vtu) or as poly data (.vtp)"};
        }
        swap_ = root->attribute("byte_order") == "BigEndian";
        long_header_ = root->attribute("header_type") == "UInt64";
        packed_with_ = root->attribute("compressor");
        if (const auto* appended = root->child("AppendedData")) {
            appended_is_text_ = appended->attribute("encoding") == "base64";
            const auto start = appended->content.find('_');
            if (start == std::string_view::npos) return damaged(file_, "its numbers are missing");
            appended_ = appended->content.substr(start + 1);
        }
        RawMesh raw;
        for (const auto& child : grid->children) {
            if (child.name != "Piece") continue;
            auto piece = kind == "PolyData" ? read_polygons(child) : read_cells(child);
            if (!piece) return piece.problem();
            for (const auto& [tag, list] : {std::pair("PointData", &piece.value().on_points),
                                            std::pair("CellData", &piece.value().on_cells)}) {
                if (const auto* arrays = child.child(tag)) {
                    for (const auto& array : arrays->children) {
                        if (array.attribute("type") == "String") continue;
                        auto values = read_array(array);
                        if (!values) return values.problem();
                        list->push_back(std::move(values.value()));
                    }
                }
            }
            if (const auto problem = add_piece(raw, piece.value(), file_)) return *problem;
        }
        return raw;
    }

  private:
    Outcome<std::vector<double>> numbers(const Xml& parent, std::string_view group, std::string_view name) {
        const auto* list = parent.child(group);
        if (list != nullptr) {
            for (const auto& array : list->children) {
                if (!name.empty() && array.attribute("Name") != name) continue;
                auto values = read_array(array);
                if (!values) return values.problem();
                return std::move(values.value().values);
            }
        }
        return damaged(file_, std::format("{} {} is missing", group, name));
    }

    Outcome<VtkPiece> read_cells(const Xml& xml) {
        VtkPiece piece;
        for (const auto& [to, group, name] :
             {std::tuple(&piece.points, "Points", ""), std::tuple(&piece.corners, "Cells", "connectivity"),
              std::tuple(&piece.ends, "Cells", "offsets"), std::tuple(&piece.kinds, "Cells", "types")}) {
            auto values = numbers(xml, group, name);
            if (!values) return values.problem();
            *to = std::move(values.value());
        }
        return check_counts(xml, std::move(piece), xml.attribute("NumberOfCells"));
    }

    Outcome<VtkPiece> read_polygons(const Xml& xml) {
        VtkPiece piece;
        for (const auto& [attribute, what] :
             {std::pair("NumberOfStrips", "strips of triangles"), std::pair("NumberOfLines", "lines"),
              std::pair("NumberOfVerts", "single points")}) {
            const auto count = xml.attribute(attribute);
            if (count.empty() || count == "0") continue;
            return Problem{"E-READ", std::format("{} holds {} {} beside its faces", file_, count, what),
                           "Save it with triangles only"};
        }
        for (const auto& [to, group, name] :
             {std::tuple(&piece.points, "Points", ""), std::tuple(&piece.corners, "Polys", "connectivity"),
              std::tuple(&piece.ends, "Polys", "offsets")}) {
            auto values = numbers(xml, group, name);
            if (!values) return values.problem();
            *to = std::move(values.value());
        }
        piece.kinds.assign(piece.ends.size(), kVtkPolygon);
        return check_counts(xml, std::move(piece), xml.attribute("NumberOfPolys"));
    }

    Outcome<VtkPiece> check_counts(const Xml& xml, VtkPiece piece, const std::string& cells) {
        if (std::to_string(piece.points.size() / 3) != xml.attribute("NumberOfPoints") ||
            std::to_string(piece.ends.size()) != cells) {
            return damaged(file_, "it holds fewer numbers than it says");
        }
        return piece;
    }

    /// The bytes of one array, in any of the ways that VTK writes them.
    std::optional<std::string> bytes_of(const Xml& xml) const {
        std::string_view source = xml.content;
        bool is_text = true;
        if (xml.attribute("format") == "appended") {
            std::size_t offset = 0;
            if (!read_number(std::string_view(xml.attribute("offset")), offset) ||
                offset > appended_.size()) {
                return std::nullopt;
            }
            source = appended_.substr(offset);
            is_text = appended_is_text_;
        }
        // In base64 a block ends with filling, so each one is undone alone.
        const auto take = [&](std::size_t from, std::size_t count) -> std::optional<std::string> {
            if (!is_text) {
                if (from > source.size() || count > source.size() - from) return std::nullopt;
                return std::string(source.substr(from, count));
            }
            auto bytes =
                from > source.size() ? std::nullopt : from_base64(source.substr(from, (count + 2) / 3 * 4));
            if (!bytes || bytes->size() < count) return std::nullopt;
            bytes->resize(count);
            return bytes;
        };
        const std::size_t word = long_header_ ? 8 : 4;
        const auto header = [&](std::size_t count) -> std::optional<std::vector<std::size_t>> {
            const auto bytes = take(0, count * word);
            if (!bytes) return std::nullopt;
            std::vector<double> list;
            long_header_ ? add_numbers<std::uint64_t>(*bytes, swap_, list)
                         : add_numbers<std::uint32_t>(*bytes, swap_, list);
            std::vector<std::size_t> sizes;
            for (const double size : list) {
                if (size > static_cast<double>(1ULL << 40U)) return std::nullopt;
                sizes.push_back(static_cast<std::size_t>(size));
            }
            return sizes;
        };
        if (packed_with_.empty()) {
            const auto size = header(1);
            if (!size) return std::nullopt;
            if (!is_text) return take(word, size->front());
            const auto all = take(0, word + size->front());
            if (!all) return std::nullopt;
            return all->substr(word);
        }
        return unpack(header, take, word, is_text);
    }

    /// Packed arrays are cut into blocks: how many, their size, the size of the last, and their packed sizes.
    static std::optional<std::string> unpack([[maybe_unused]] const auto& header,
                                             [[maybe_unused]] const auto& take,
                                             [[maybe_unused]] std::size_t word,
                                             [[maybe_unused]] bool is_text) {
#ifdef MATRIX_ZLIB
        const auto start = header(3);
        if (!start || start->at(0) > (1U << 24U) || start->at(1) > (1U << 30U)) return std::nullopt;
        const std::size_t blocks = start->at(0);
        if (blocks == 0) return std::string();
        const auto sizes = header(3 + blocks);
        if (!sizes) return std::nullopt;
        std::size_t total = 0;
        for (std::size_t i = 0; i < blocks; ++i) total += sizes->at(3 + i);
        const std::size_t head = (3 + blocks) * word;
        const auto packed = take(is_text ? (head + 2) / 3 * 4 : head, total);
        if (!packed) return std::nullopt;
        std::string result;
        std::size_t at = 0;
        for (std::size_t i = 0; i < blocks; ++i) {
            const bool is_short = i + 1 == blocks && start->at(2) != 0;
            if (is_short && start->at(2) > start->at(1)) return std::nullopt;
            std::string block(start->at(is_short ? 2 : 1), '\0');
            uLongf size = block.size();
            if (uncompress(reinterpret_cast<Bytef*>(block.data()), &size,
                           reinterpret_cast<const Bytef*>(packed->data() + at), sizes->at(3 + i)) != Z_OK ||
                size != block.size()) {
                return std::nullopt;
            }
            at += sizes->at(3 + i);
            result += block;
        }
        return result;
#else
        return std::nullopt;
#endif
    }

    Outcome<VtkArray> read_array(const Xml& xml) const {
        VtkArray array;
        array.name = xml.attribute("Name");
        const auto width = xml.attribute("NumberOfComponents");
        if (!width.empty() && (!read_number(std::string_view(width), array.width) || array.width == 0)) {
            return damaged(file_, "a list has no width");
        }
        const auto type = xml.attribute("type");
        array.whole = !type.starts_with("Float");
        if (xml.attribute("format") == "ascii") {
            auto rest = xml.content;
            for (auto word = next_word(rest); !word.empty(); word = next_word(rest)) {
                if (!read_number(word, array.values.emplace_back())) {
                    return damaged(file_, std::format("{} holds something that is not a number", array.name));
                }
            }
            return array;
        }
        if (!packed_with_.empty() && !kCanUnpack.contains(packed_with_)) {
            return Problem{
                "E-READ",
                std::format("{} is packed with {}, which cannot be undone here", file_, packed_with_),
                "Save it again without compression"};
        }
        const auto bytes = bytes_of(xml);
        if (!bytes) return damaged(file_, std::format("the numbers of {} are not complete", array.name));
        const auto add = [&]<class T>(std::string_view name, T) {
            if (type == name) add_numbers<T>(*bytes, swap_, array.values);
            return type == name;
        };
        if (!(add("Float64", double{}) || add("Float32", float{}) || add("Int64", std::int64_t{}) ||
              add("UInt64", std::uint64_t{}) || add("Int32", std::int32_t{}) ||
              add("UInt32", std::uint32_t{}) || add("Int16", std::int16_t{}) ||
              add("UInt16", std::uint16_t{}) || add("Int8", std::int8_t{}) || add("UInt8", std::uint8_t{}))) {
            return damaged(file_, std::format("{} is of an unknown type", array.name));
        }
        return array;
    }

    std::string_view data_, appended_;
    const std::string& file_;
    std::string packed_with_;
    bool swap_ = false, long_header_ = false, appended_is_text_ = false;
};

}  // namespace

Outcome<RawMesh> read_vtk_xml(std::string_view data, const std::string& file) {
    return Reader(data, file).read();
}

}  // namespace matrix::geometry::formats
