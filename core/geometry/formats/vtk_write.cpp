#include <algorithm>
#include <cstdint>
#include <format>

#include "core/geometry/formats/formats.hpp"
#include "core/geometry/formats/vtk_cells.hpp"
#include "core/geometry/formats/xml.hpp"

namespace matrix::geometry::formats {
namespace {

/// Raw numbers after the text part of the file. Each block starts with its size in bytes.
class Blocks {
  public:
    template <class T>
    std::size_t add(const std::vector<T>& values) {
        const std::size_t offset = data_.size();
        const std::uint64_t bytes = values.size() * sizeof(T);
        data_.append(reinterpret_cast<const char*>(&bytes), sizeof bytes);
        data_.append(reinterpret_cast<const char*>(values.data()), bytes);
        return offset;
    }
    [[nodiscard]] const std::string& data() const { return data_; }

  private:
    std::string data_;
};

std::string array_tag(std::string_view type, std::string_view name, std::size_t width, std::size_t offset) {
    return std::format(
        "<DataArray type=\"{}\" Name=\"{}\" NumberOfComponents=\"{}\" format=\"appended\" offset=\"{}\"/>\n",
        type, xml_text(name), width, offset);
}

std::string begin(std::string_view type, std::string_view note) {
    std::string text = "<?xml version=\"1.0\"?>\n";
    if (!note.empty()) text += std::format("<!-- {} -->\n", note);
    return text + std::format(
                      "<VTKFile type=\"{0}\" version=\"1.0\" byte_order=\"LittleEndian\" "
                      "header_type=\"UInt64\">\n<{0}>\n",
                      type);
}

std::string end(std::string_view type, const Blocks& blocks) {
    return std::format("</Piece>\n</{}>\n<AppendedData encoding=\"raw\">\n_", type) + blocks.data() +
           "\n</AppendedData>\n</VTKFile>\n";
}

std::vector<double> flat(const std::vector<Point>& points) {
    std::vector<double> list;
    list.reserve(3 * points.size());
    for (const auto& p : points) list.insert(list.end(), p.begin(), p.end());
    return list;
}

/// 1 for each member, 0 for the others.
std::vector<std::uint8_t> row(std::size_t count, const std::vector<std::int32_t>& members) {
    std::vector<std::uint8_t> values(count, 0);
    for (const auto member : members) values[static_cast<std::size_t>(member)] = 1;
    return values;
}

Problem wrong_count(const Field& field) {
    return {"E-RESULT", std::format("{} has the wrong number of values", field.name),
            "Read the results again"};
}

using CellFaces = std::vector<std::vector<std::int32_t>>;  ///< seen from inside, counter-clockwise

/// The eight corners in the order of VTK, or none if the cell is no block of six faces with four corners.
std::vector<std::int32_t> as_block(const CellFaces& faces) {
    if (faces.size() != 6 || std::ranges::any_of(faces, [](const auto& f) { return f.size() != 4; }))
        return {};
    auto corners = faces.front();
    const auto low = corners;
    const auto is_low = [&](std::int32_t point) { return std::ranges::find(low, point) != low.end(); };
    for (const auto corner : low) {
        std::int32_t above = -1;
        for (std::size_t f = 1; f < 6; ++f) {
            for (std::size_t n = 0; n < 4; ++n) {
                const auto a = faces[f][n], b = faces[f][(n + 1) % 4];
                if (a == corner && !is_low(b)) above = b;
                if (b == corner && !is_low(a)) above = a;
            }
        }
        if (above < 0 || std::ranges::find(corners, above) != corners.end()) return {};
        corners.push_back(above);
    }
    return corners;
}

std::vector<CellFaces> faces_of_cells(const CellMesh& mesh) {
    std::vector<CellFaces> all(mesh.count);
    for (std::size_t f = 0; f < mesh.ends.size(); ++f) {
        auto corners = mesh.face(f);
        const auto [first, second] = mesh.cells[f];
        if (second >= 0) all[static_cast<std::size_t>(second)].push_back(corners);
        std::ranges::reverse(corners);
        all[static_cast<std::size_t>(first)].push_back(std::move(corners));
    }
    return all;
}

}  // namespace

Outcome<std::string> write_vtu(const Mesh& mesh, const std::vector<Field>& fields, std::string_view note) {
    Blocks blocks;
    std::vector<std::int32_t> corners;
    std::vector<std::int64_t> ends;
    const bool curved = !mesh.middles.empty();
    std::vector<std::uint8_t> kinds(mesh.tets.size(), curved ? kVtkCurvedTet : kVtkTet);
    for (std::size_t n = 0; n < mesh.tets.size(); ++n) {
        corners.insert(corners.end(), mesh.tets[n].begin(), mesh.tets[n].end());
        if (curved) corners.insert(corners.end(), mesh.middles[n].begin(), mesh.middles[n].end());
        ends.push_back(static_cast<std::int64_t>(corners.size()));
    }
    std::vector<std::size_t> first_face;  // of each region, as a cell
    for (const auto& region : mesh.regions) {
        first_face.push_back(ends.size());
        if (!fields.empty()) continue;
        for (const auto& face : region.faces) {
            corners.insert(corners.end(), face.begin(), face.end());
            ends.push_back(static_cast<std::int64_t>(corners.size()));
            kinds.push_back(kVtkTriangle);
        }
    }
    std::string text = begin("UnstructuredGrid", note);
    text +=
        std::format("<Piece NumberOfPoints=\"{}\" NumberOfCells=\"{}\">\n", mesh.points.size(), ends.size());
    text += "<Points>\n" + array_tag("Float64", "Points", 3, blocks.add(flat(mesh.points)));
    text += "</Points>\n<Cells>\n" + array_tag("Int32", "connectivity", 1, blocks.add(corners));
    text += array_tag("Int64", "offsets", 1, blocks.add(ends));
    text += array_tag("UInt8", "types", 1, blocks.add(kinds)) + "</Cells>\n";
    for (const bool on_points : {true, false}) {
        const std::string_view tag = on_points ? "PointData" : "CellData";
        text += std::format("<{}>\n", tag);
        for (const auto& field : fields) {
            if (field.on_points != on_points) continue;
            if (field.values.size() != field.width * (on_points ? mesh.points.size() : mesh.tets.size())) {
                return wrong_count(field);
            }
            text += array_tag("Float64", field.name, field.width, blocks.add(field.values));
        }
        for (std::size_t r = 0; r < mesh.regions.size(); ++r) {
            const auto& region = mesh.regions[r];
            auto values = on_points ? row(mesh.points.size(), region.points) : row(ends.size(), region.tets);
            if (!on_points && fields.empty()) {
                for (std::size_t f = 0; f < region.faces.size(); ++f) values[first_face[r] + f] = 1;
            }
            if (std::ranges::find(values, 1) == values.end()) continue;
            text += array_tag("UInt8", std::string(kRegion) + region.name, 1, blocks.add(values));
        }
        text += std::format("</{}>\n", tag);
    }
    return text + end("UnstructuredGrid", blocks);
}

Outcome<std::string> write_vtu(const CellMesh& mesh, const std::vector<Field>& fields,
                               std::string_view note) {
    Blocks blocks;
    std::vector<std::int64_t> corners, ends, faces, face_ends;
    std::vector<std::uint8_t> kinds;
    for (const auto& cell : faces_of_cells(mesh)) {
        const auto block = as_block(cell);
        kinds.push_back(block.empty() ? kVtkAnyCell : kVtkHex);
        std::vector<std::int32_t> own = block;
        if (block.empty()) {
            faces.push_back(static_cast<std::int64_t>(cell.size()));
            for (const auto& face : cell) {
                faces.push_back(static_cast<std::int64_t>(face.size()));
                faces.insert(faces.end(), face.begin(), face.end());
                own.insert(own.end(), face.begin(), face.end());
            }
            std::ranges::sort(own);
            own.erase(std::unique(own.begin(), own.end()), own.end());
        }
        corners.insert(corners.end(), own.begin(), own.end());
        ends.push_back(static_cast<std::int64_t>(corners.size()));
        face_ends.push_back(block.empty() ? static_cast<std::int64_t>(faces.size()) : -1);
    }
    std::string text = begin("UnstructuredGrid", note);
    text +=
        std::format("<Piece NumberOfPoints=\"{}\" NumberOfCells=\"{}\">\n", mesh.points.size(), mesh.count);
    text += "<Points>\n" + array_tag("Float64", "Points", 3, blocks.add(flat(mesh.points)));
    text += "</Points>\n<Cells>\n" + array_tag("Int64", "connectivity", 1, blocks.add(corners));
    text += array_tag("Int64", "offsets", 1, blocks.add(ends));
    text += array_tag("UInt8", "types", 1, blocks.add(kinds));
    if (!faces.empty()) {
        text += array_tag("Int64", "faces", 1, blocks.add(faces));
        text += array_tag("Int64", "faceoffsets", 1, blocks.add(face_ends));
    }
    text += "</Cells>\n";
    for (const bool on_points : {true, false}) {
        const std::string_view tag = on_points ? "PointData" : "CellData";
        text += std::format("<{}>\n", tag);
        for (const auto& field : fields) {
            if (field.on_points != on_points) continue;
            if (field.values.size() != field.width * (on_points ? mesh.points.size() : mesh.count)) {
                return wrong_count(field);
            }
            text += array_tag("Float64", field.name, field.width, blocks.add(field.values));
        }
        text += std::format("</{}>\n", tag);
    }
    return text + end("UnstructuredGrid", blocks);
}

std::string write_vtp(const Surface& surface, std::string_view note) {
    Blocks blocks;
    std::vector<std::int32_t> corners;
    std::vector<std::int64_t> ends;
    for (const auto& t : surface.triangles) {
        corners.insert(corners.end(), t.begin(), t.end());
        ends.push_back(static_cast<std::int64_t>(corners.size()));
    }
    std::string text = begin("PolyData", note);
    text += std::format("<Piece NumberOfPoints=\"{}\" NumberOfPolys=\"{}\">\n<Points>\n",
                        surface.points.size(), ends.size());
    text += array_tag("Float64", "Points", 3, blocks.add(flat(surface.points))) + "</Points>\n<Polys>\n";
    text += array_tag("Int32", "connectivity", 1, blocks.add(corners));
    text += array_tag("Int64", "offsets", 1, blocks.add(ends)) + "</Polys>\n";
    return text + end("PolyData", blocks);
}

}  // namespace matrix::geometry::formats
