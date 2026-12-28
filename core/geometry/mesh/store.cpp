#include "core/geometry/mesh/store.hpp"

#include <algorithm>
#include <cstring>
#include <format>
#include <map>
#include <sstream>

#include "core/geometry/mesh/quality.hpp"

namespace matrix::geometry {
namespace {

/// Other programs skip this part of a Gmsh file.
constexpr std::string_view kInMetres = "$Comments\nThe Matrix, lengths in metres\n$EndComments\n";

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
        type, name, width, offset);
}

}  // namespace

Outcome<files::Written> write_vtu(const std::filesystem::path& path, const Mesh& mesh,
                                  const std::vector<Field>& fields) {
    Blocks blocks;
    std::vector<double> points;
    for (const auto& p : mesh.points) points.insert(points.end(), p.begin(), p.end());
    std::vector<std::int32_t> corners;
    std::vector<std::int64_t> ends;
    const bool curved = !mesh.middles.empty();
    for (std::size_t n = 0; n < mesh.tets.size(); ++n) {
        corners.insert(corners.end(), mesh.tets[n].begin(), mesh.tets[n].end());
        if (curved) corners.insert(corners.end(), mesh.middles[n].begin(), mesh.middles[n].end());
        ends.push_back(static_cast<std::int64_t>(corners.size()));
    }
    std::string text =
        "<?xml version=\"1.0\"?>\n<VTKFile type=\"UnstructuredGrid\" version=\"1.0\" "
        "byte_order=\"LittleEndian\" header_type=\"UInt64\">\n<UnstructuredGrid>\n";
    text += std::format("<Piece NumberOfPoints=\"{}\" NumberOfCells=\"{}\">\n", mesh.points.size(),
                        mesh.tets.size());
    text += "<Points>\n" + array_tag("Float64", "Points", 3, blocks.add(points)) + "</Points>\n<Cells>\n";
    text += array_tag("Int32", "connectivity", 1, blocks.add(corners));
    text += array_tag("Int64", "offsets", 1, blocks.add(ends));
    constexpr std::uint8_t kVtkTetra = 10, kVtkQuadraticTetra = 24;
    text += array_tag(
        "UInt8", "types", 1,
        blocks.add(std::vector<std::uint8_t>(mesh.tets.size(), curved ? kVtkQuadraticTetra : kVtkTetra)));
    text += "</Cells>\n";
    for (const bool on_points : {true, false}) {
        const std::string_view tag = on_points ? "PointData" : "CellData";
        text += std::format("<{}>\n", tag);
        for (const auto& field : fields) {
            if (field.on_points != on_points) continue;
            if (field.values.size() != field.width * (on_points ? mesh.points.size() : mesh.tets.size())) {
                return Problem{"E-RESULT", std::format("{} has the wrong number of values", field.name),
                               "Read the results again"};
            }
            text += array_tag("Float64", field.name, field.width, blocks.add(field.values));
        }
        text += std::format("</{}>\n", tag);
    }
    text += "</Piece>\n</UnstructuredGrid>\n<AppendedData encoding=\"raw\">\n_";
    return files::write_safely(path, text + blocks.data() + "\n</AppendedData>\n</VTKFile>\n");
}

Outcome<Mesh> read_msh(const std::filesystem::path& path) {
    const auto data = files::read_all(path);
    if (!data) return data.problem();
    const Problem damaged{"E-READ",
                          std::format("{} is not a complete text Gmsh 2.2 file", path.filename().string()),
                          "Create the mesh again"};
    std::istringstream in(data.value());
    std::string word;
    double version = 0.0;
    int binary = 1;
    if (!(in >> word >> version >> binary) || word != "$MeshFormat" || version < 2.0 || version >= 3.0 ||
        binary != 0) {
        return damaged;
    }
    Mesh mesh;
    std::map<long long, std::int32_t> place;
    bool complete = false;  // the last line is there, so the last number was not cut
    while (in >> word) {
        std::size_t count = 0;
        if (word == "$Nodes") {
            if (!(in >> count)) return damaged;
            for (std::size_t i = 0; i < count; ++i) {
                long long number = 0;
                Point p{};
                if (!(in >> number >> p[0] >> p[1] >> p[2])) return damaged;
                place[number] = static_cast<std::int32_t>(mesh.points.size());
                mesh.points.push_back(p);
            }
        } else if (word == "$Elements") {
            if (!(in >> count)) return damaged;
            for (std::size_t i = 0; i < count; ++i) {
                long long number = 0;
                int kind = 0, tags = 0;
                if (!(in >> number >> kind >> tags) || tags < 0) return damaged;
                for (long long tag = 0; tags > 0 && in >> tag;) --tags;
                // Gmsh also writes the skin: points (15), lines (1), and triangles (2).
                if (kind == 15 || kind == 1 || kind == 2) {
                    for (int corners = kind == 15 ? 1 : kind + 1; corners > 0 && in >> number;) --corners;
                    if (!in) return damaged;
                    continue;
                }
                if (kind != 4) {
                    return Problem{
                        "E-READ",
                        std::format("{} holds elements of Gmsh's kind {}", path.filename().string(), kind),
                        "Only solids of elements with four corners can be read. Mesh it that way"};
                }
                Tet tet{};
                for (auto& corner : tet) {
                    in >> number;
                    const auto found = place.find(number);
                    if (!in || found == place.end()) return damaged;
                    corner = found->second;
                }
                mesh.tets.push_back(tet);
            }
            complete = in >> word && word == "$EndElements";
        }
    }
    if (!complete) return damaged;
    if (mesh.tets.empty()) {
        return Problem{"E-READ", std::format("{} holds no solid elements", path.filename().string()),
                       "Mesh the inside of the shape too"};
    }
    // fTetWild numbers corners the other way round. Turning all of them keeps single faults visible.
    if (check_quality(mesh).volume_m3 < 0.0) {
        for (auto& t : mesh.tets) std::swap(t[1], t[2]);
    }
    return mesh;
}

Outcome<files::Written> write_msh(const std::filesystem::path& path, const Mesh& mesh) {
    std::string text = "$MeshFormat\n2.2 0 8\n$EndMeshFormat\n" + std::string(kInMetres);
    text += std::format("$Nodes\n{}\n", mesh.points.size());
    for (std::size_t i = 0; i < mesh.points.size(); ++i) {
        const auto& p = mesh.points[i];
        text += std::format("{} {} {} {}\n", i + 1, p[0], p[1], p[2]);
    }
    text += std::format("$EndNodes\n$Elements\n{}\n", mesh.tets.size());
    for (std::size_t i = 0; i < mesh.tets.size(); ++i) {
        const auto& t = mesh.tets[i];
        text += std::format("{} 4 2 1 1 {} {} {} {}\n", i + 1, t[0] + 1, t[1] + 1, t[2] + 1, t[3] + 1);
    }
    return files::write_safely(path, text + "$EndElements\n");
}

Outcome<Mesh> read_mesh(const std::filesystem::path& path, const std::optional<units::Unit>& unit) {
    const auto data = files::read_all(path);
    if (!data) return data.problem();
    const bool in_metres = data.value().find(kInMetres) != std::string::npos;
    if (!in_metres && !unit) {
        return Problem{"E-UNIT", std::format("{} does not say its unit", path.filename().string()),
                       "Say whether it is in mm, cm, m, or inch"};
    }
    if (unit && unit->dimension != units::kLength) {
        return Problem{"E-UNIT", std::format("{} is not a length", unit->text), "Use mm, cm, m, or inch"};
    }
    if (in_metres && unit && unit->factor != 1.0) {
        return Problem{
            "E-UNIT",
            std::format("{} says that it is in metres, not {}", path.filename().string(), unit->text),
            "Leave the unit out"};
    }
    auto mesh = read_msh(path);
    if (mesh && !in_metres) {
        for (auto& p : mesh.value().points) p = unit->factor * p;
    }
    return mesh;
}

}  // namespace matrix::geometry
