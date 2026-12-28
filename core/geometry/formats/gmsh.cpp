#include <array>
#include <map>

#include "core/geometry/formats/formats.hpp"
#include "core/geometry/formats/text.hpp"

namespace matrix::geometry::formats {
namespace {

/// Corners of Gmsh's kinds of elements, by their number from 1.
constexpr std::array<int, 19> kCorners{2, 3, 4, 4, 8, 6, 5, 3, 6, 9, 10, 27, 18, 14, 1, 8, 20, 15, 13};
constexpr int kTriangle = 2, kTet = 4, kPoint = 15;
constexpr std::array<std::string_view, 4> kDimensions{"point", "line", "surface", "volume"};

int dimension_of(int kind) {
    if (kind == kPoint) return 0;
    if (kind == 1 || kind == 8) return 1;
    return kind == kTriangle ? 2 : 3;
}

using Tag = std::pair<int, Number>;  ///< dimension and number of a physical group

class Reader {
  public:
    Reader(std::string_view data, const std::string& file) : rest_(data), file_(file) {}

    Outcome<RawMesh> read() {
        double version = 0.0;
        int binary = 0;
        if (next_word(rest_) != "$MeshFormat" || !read(version) || !read(binary)) return fault("no header");
        if (binary != 0) {
            return Problem{"E-READ", std::format("{} is a binary Gmsh file", file_),
                           "Save it as text: in Gmsh, switch off \"Binary\""};
        }
        const bool old = version >= 2.0 && version < 3.0;
        if (!old && version != 4.1) {
            return Problem{"E-READ", std::format("{} is of Gmsh's version {}", file_, version),
                           "Save it as version 2.2 or 4.1"};
        }
        bool complete = false;  // the last line is there, so the last number was not cut
        for (auto word = next_word(rest_); !word.empty(); word = next_word(rest_)) {
            bool good = true;
            if (word == "$PhysicalNames") good = names();
            if (word == "$Entities") good = entities();
            if (word == "$Nodes") good = old ? nodes_2() : nodes_4();
            if (word == "$Elements") {
                good = old ? elements_2() : elements_4();
                complete = good && next_word(rest_) == "$EndElements";
            }
            if (word == "$Periodic") mesh_.left_out["links between repeated sides"] += 1;
            if (!good) return fault(reason_);
        }
        if (!complete) return fault(reason_);
        group_members();
        return std::move(mesh_);
    }

  private:
    [[nodiscard]] Problem fault(std::string_view reason) const {
        return {"E-READ", std::format("{} is not a complete Gmsh file: {}", file_, reason),
                "Create the mesh again"};
    }
    bool read(auto& number) { return read_number(next_word(rest_), number); }
    bool skip(Number words) {
        while (words > 0 && !next_word(rest_).empty()) --words;
        return words <= 0;
    }

    bool names() {
        std::size_t count = 0;
        if (!read(count)) return false;
        for (std::size_t i = 0; i < count; ++i) {
            Tag tag{};
            if (!read(tag.first) || !read(tag.second)) return false;
            const auto line = next_line(rest_);
            const auto text = trim(line.value_or(""));
            if (text.size() < 2 || text.front() != '"' || text.back() != '"') return false;
            names_[tag] = text.substr(1, text.size() - 2);
        }
        return true;
    }

    /// Version 4.1 names groups for shapes, and elements for the shape they are on.
    bool entities() {
        std::array<std::size_t, 4> counts{};
        for (auto& count : counts) {
            if (!read(count)) return false;
        }
        for (int dimension = 0; dimension < 4; ++dimension) {
            for (std::size_t i = 0; i < counts[static_cast<std::size_t>(dimension)]; ++i) {
                Number number = 0, groups = 0, borders = 0;
                if (!read(number) || !skip(dimension == 0 ? 3 : 6) || !read(groups)) return false;
                for (; groups > 0; --groups) {
                    Number group = 0;
                    if (!read(group)) return false;
                    entities_[{dimension, number}].push_back(group);
                }
                if (dimension > 0 && (!read(borders) || !skip(borders))) return false;
            }
        }
        return true;
    }

    bool nodes_2() {
        std::size_t count = 0;
        if (!read(count)) return false;
        for (std::size_t i = 0; i < count; ++i) {
            RawMesh::Node node{};
            if (!read(node.number) || !read_point(rest_, node.place)) return false;
            mesh_.nodes.push_back(node);
        }
        return true;
    }

    bool nodes_4() {
        std::size_t blocks = 0;
        if (!read(blocks) || !skip(3)) return false;
        for (std::size_t block = 0; block < blocks; ++block) {
            int on_shape = 0;
            std::size_t count = 0;
            if (!skip(2) || !read(on_shape) || !read(count)) return false;
            if (on_shape != 0) return reason_ = "points with places on a shape are not supported", false;
            const std::size_t first = mesh_.nodes.size();
            for (std::size_t i = 0; i < count; ++i) {
                RawMesh::Node node{};
                if (!read(node.number)) return false;
                mesh_.nodes.push_back(node);
            }
            for (std::size_t i = first; i < mesh_.nodes.size(); ++i) {
                if (!read_point(rest_, mesh_.nodes[i].place)) return false;
            }
        }
        return true;
    }

    bool elements_2() {
        std::size_t count = 0;
        if (!read(count)) return false;
        for (std::size_t i = 0; i < count; ++i) {
            Number number = 0, tags = 0, group = 0;
            int kind = 0;
            if (!read(number) || !read(kind) || !read(tags) || tags < 0) return false;
            if (tags > 0 && !read(group)) return false;
            if (!skip(tags - 1)) return false;
            if (!element(number, kind, group == 0 ? std::vector<Number>{} : std::vector{group})) return false;
        }
        return true;
    }

    bool elements_4() {
        std::size_t blocks = 0;
        if (!read(blocks) || !skip(3)) return false;
        for (std::size_t block = 0; block < blocks; ++block) {
            Tag entity{};
            int kind = 0;
            std::size_t count = 0;
            if (!read(entity.first) || !read(entity.second) || !read(kind) || !read(count)) return false;
            static const std::vector<Number> none;
            const auto found = entities_.find(entity);
            const auto& groups = found == entities_.end() ? none : found->second;
            for (std::size_t i = 0; i < count; ++i) {
                Number number = 0;
                if (!read(number) || !element(number, kind, groups)) return false;
            }
        }
        return true;
    }

    bool element(Number number, int kind, const std::vector<Number>& groups) {
        if (kind < 1 || kind > static_cast<int>(kCorners.size())) {
            return reason_ = "it holds an unknown kind of element", false;
        }
        const auto remember = [&](int dimension) {
            for (const auto group : groups) members_[{dimension, group}].push_back(number);
        };
        const auto corners = [&](auto& list) {
            return std::ranges::all_of(list, [&](Number& corner) { return read(corner); });
        };
        if (kind == kTet) {
            auto& tet = mesh_.tets.emplace_back(RawMesh::Element<4>{number, {}});
            remember(3);
            return corners(tet.corners);
        }
        if (kind == kTriangle) {
            auto& triangle = mesh_.triangles.emplace_back(RawMesh::Element<3>{number, {}});
            remember(2);
            return corners(triangle.corners);
        }
        if (kind == kPoint) {
            Number point = 0;
            if (!read(point)) return false;
            for (const auto group : groups) members_[{0, group}].push_back(point);
            return true;
        }
        if (dimension_of(kind) == 1) {
            ++mesh_.left_out["lines"];
        } else {
            ++mesh_.unusable[std::format("Gmsh's kind {}", kind)];
        }
        return skip(kCorners[static_cast<std::size_t>(kind - 1)]);
    }

    /// Without names, groups only say something if there is more than one of the same dimension.
    void group_members() {
        std::array<int, 4> count{};
        for (const auto& [tag, members] : members_) ++count[static_cast<std::size_t>(tag.first)];
        for (const auto& [tag, members] : members_) {
            const auto name = names_.find(tag);
            const auto dimension = static_cast<std::size_t>(tag.first);
            if (name == names_.end() && count[dimension] < 2) continue;
            auto& group =
                mesh_.group(name != names_.end() ? name->second
                                                 : std::format("{} {}", kDimensions[dimension], tag.second));
            auto& list = dimension == 0 ? group.points : group.elements;
            list.insert(list.end(), members.begin(), members.end());
        }
    }

    std::string_view rest_;
    const std::string& file_;
    std::string reason_ = "it ends too early, or a number is damaged";
    RawMesh mesh_;
    std::map<Tag, std::string> names_;
    std::map<Tag, std::vector<Number>> entities_, members_;
};

/// The groups of a mesh with a number and a dimension each, as both versions write them.
std::string physical_names(const Mesh& mesh) {
    std::string lines;
    std::size_t count = 0;
    for (std::size_t i = 0; i < mesh.regions.size(); ++i) {
        const auto& region = mesh.regions[i];
        for (const auto& [used, dimension] :
             {std::pair(!region.points.empty(), 0), {!region.faces.empty(), 2}, {!region.tets.empty(), 3}}) {
            if (!used) continue;
            lines += std::format("{} {} \"{}\"\n", dimension, i + 1, region.name);
            ++count;
        }
    }
    return count == 0 ? "" : std::format("$PhysicalNames\n{}\n{}$EndPhysicalNames\n", count, lines);
}

std::string header(std::string_view version, std::string_view note) {
    return std::format("$MeshFormat\n{} 0 8\n$EndMeshFormat\n$Comments\n{}\n$EndComments\n", version, note);
}

std::string corners_text(const auto& corners) {
    std::string text;
    for (const auto corner : corners) text += std::format(" {}", corner + 1);
    return text;
}

}  // namespace

Outcome<RawMesh> read_gmsh(std::string_view data, const std::string& file) {
    return Reader(data, file).read();
}

std::string write_gmsh_2(const Mesh& mesh, std::string_view note) {
    std::string text = header("2.2", note) + physical_names(mesh);
    text += std::format("$Nodes\n{}\n", mesh.points.size());
    for (std::size_t i = 0; i < mesh.points.size(); ++i) {
        const auto& p = mesh.points[i];
        text += std::format("{} {} {} {}\n", i + 1, p[0], p[1], p[2]);
    }
    std::string elements;
    std::size_t number = 0;
    // This version has one group for each element, so the first region wins. The report says so.
    std::vector<std::size_t> group(mesh.tets.size(), mesh.regions.empty() ? 1 : 0);
    for (std::size_t r = mesh.regions.size(); r-- > 0;) {
        for (const auto tet : mesh.regions[r].tets) group[static_cast<std::size_t>(tet)] = r + 1;
    }
    for (std::size_t i = 0; i < mesh.tets.size(); ++i) {
        elements += std::format("{} 4 2 {} {}{}\n", ++number, group[i], std::max<std::size_t>(group[i], 1),
                                corners_text(mesh.tets[i]));
    }
    for (std::size_t r = 0; r < mesh.regions.size(); ++r) {
        for (const auto& face : mesh.regions[r].faces) {
            elements += std::format("{} 2 2 {} {}{}\n", ++number, r + 1, r + 1, corners_text(face));
        }
        for (const auto point : mesh.regions[r].points) {
            elements += std::format("{} 15 2 {} {} {}\n", ++number, r + 1, r + 1, point + 1);
        }
    }
    return text + std::format("$EndNodes\n$Elements\n{}\n", number) + elements + "$EndElements\n";
}

std::string write_gmsh_4(const Mesh& mesh, std::string_view note) {
    const auto solids = families(mesh, mesh.tets.size(), &Region::tets);
    std::string points, surfaces, volumes, blocks;
    std::size_t point_count = 0, surface_count = 0, block_count = 0, number = 0;
    for (std::size_t r = 0; r < mesh.regions.size(); ++r) {
        const auto& region = mesh.regions[r];
        if (!region.points.empty()) {
            points += std::format("{} 0 0 0 1 {}\n", r + 1, r + 1), ++point_count, ++block_count;
            blocks += std::format("0 {} {} {}\n", r + 1, kPoint, region.points.size());
            for (const auto point : region.points) blocks += std::format("{} {}\n", ++number, point + 1);
        }
        if (!region.faces.empty()) {
            surfaces += std::format("{} 0 0 0 0 0 0 1 {} 0\n", r + 1, r + 1), ++surface_count, ++block_count;
            blocks += std::format("2 {} {} {}\n", r + 1, kTriangle, region.faces.size());
            for (const auto& face : region.faces) {
                blocks += std::format("{}{}\n", ++number, corners_text(face));
            }
        }
    }
    for (std::size_t f = 0; f < solids.size(); ++f) {
        volumes += std::format("{} 0 0 0 0 0 0 {}", f + 1, solids[f].regions.size());
        for (const auto region : solids[f].regions) volumes += std::format(" {}", region + 1);
        volumes += " 0\n";
        blocks += std::format("3 {} {} {}\n", f + 1, kTet, solids[f].members.size()), ++block_count;
        for (const auto tet : solids[f].members) {
            blocks += std::format("{}{}\n", ++number, corners_text(mesh.tets[tet]));
        }
    }
    std::string text = header("4.1", note) + physical_names(mesh);
    text += std::format("$Entities\n{} 0 {} {}\n", point_count, surface_count, solids.size());
    text += points + surfaces + volumes + "$EndEntities\n";
    const auto count = mesh.points.size();
    text += std::format("$Nodes\n1 {0} 1 {0}\n3 1 0 {0}\n", count);
    for (std::size_t i = 0; i < count; ++i) text += std::format("{}\n", i + 1);
    for (const auto& p : mesh.points) text += std::format("{} {} {}\n", p[0], p[1], p[2]);
    text += std::format("$EndNodes\n$Elements\n{0} {1} 1 {1}\n", block_count, number);
    return text + blocks + "$EndElements\n";
}

}  // namespace matrix::geometry::formats
