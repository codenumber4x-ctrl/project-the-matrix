#include <map>

#include "core/geometry/formats/formats.hpp"
#include "core/geometry/formats/text.hpp"
#include "core/geometry/formats/xml.hpp"

namespace matrix::geometry::formats {
namespace {

constexpr std::string_view kGaps = " \t\r\n,";

/// Numbers in a list such as 1,2,3. Nothing if one of them is damaged.
std::optional<std::vector<Number>> numbers_in(std::string_view text) {
    std::vector<Number> numbers;
    for (auto word = next_word(text, kGaps); !word.empty(); word = next_word(text, kGaps)) {
        if (!read_number(word, numbers.emplace_back())) return std::nullopt;
    }
    return numbers;
}

class Reader {
  public:
    explicit Reader(const std::string& file) : file_(file) {}

    Outcome<RawMesh> read(std::string_view data) {
        const auto root = parse_xml(data);
        if (!root || root->name != "febio_spec") return damaged(file_, "it is not a complete FEBio file");
        const auto version = root->attribute("version");
        if (version != "2.5" && version != "3.0" && version != "4.0") {
            return Problem{"E-READ", std::format("{} is of FEBio's file version {}", file_, version),
                           "Save it as version 4.0, for example in FEBio Studio"};
        }
        const auto* mesh = root->child(version == "2.5" ? "Geometry" : "Mesh");
        if (mesh == nullptr) return damaged(file_, "it has no mesh");
        if (!mesh->attribute("from").empty()) {
            return Problem{"E-READ", std::format("The mesh of {} is in {}", file_, mesh->attribute("from")),
                           "Read that file instead"};
        }
        std::size_t parts = 0;
        for (const auto& child : mesh->children) parts += child.name == "Elements";
        for (const auto& child : mesh->children) {
            if (!section(child, parts > 1)) {
                return damaged(file_, std::format("{} {} is damaged", child.name, child.attribute("name")));
            }
        }
        return std::move(mesh_);
    }

  private:
    bool section(const Xml& xml, bool many_parts) {
        const auto name = xml.attribute("name");
        if (xml.name == "Nodes") return nodes(xml);
        if (xml.name == "Elements") return elements(xml, many_parts ? name : "");
        if (xml.name == "NodeSet") return members(xml, mesh_.group(name).points);
        if (xml.name == "ElementSet") return members(xml, mesh_.group(name).elements);
        if (xml.name == "Surface") {
            for (const auto& face : xml.children) {
                const auto corners = numbers_in(face.content);
                if (!corners) return false;
                if (face.name != "tri3") {
                    ++mesh_.unusable[std::format("kind {}", face.name)];
                } else if (corners->size() != 3) {
                    return false;
                } else {
                    mesh_.group(name).faces.push_back({corners->at(0), corners->at(1), corners->at(2)});
                }
            }
            return true;
        }
        ++mesh_.left_out[std::format("lists of kind {}", xml.name)];
        return true;
    }

    bool nodes(const Xml& xml) {
        for (const auto& child : xml.children) {
            RawMesh::Node node{};
            const auto id = child.attribute("id");
            auto text = child.content;
            if (!read_number(std::string_view(id), node.number) || !read_point(text, node.place, kGaps)) {
                return false;
            }
            mesh_.nodes.push_back(node);
        }
        return true;
    }

    bool elements(const Xml& xml, const std::string& part) {
        const auto type = xml.attribute("type");
        for (const auto& child : xml.children) {
            Number number = 0;
            const auto id = child.attribute("id");
            const auto corners = numbers_in(child.content);
            if (!corners || !read_number(std::string_view(id), number)) return false;
            if (type == "tet4") {
                if (corners->size() != 4) return false;
                mesh_.tets.push_back(
                    {number, {corners->at(0), corners->at(1), corners->at(2), corners->at(3)}});
            } else if (type == "tri3") {
                if (corners->size() != 3) return false;
                mesh_.triangles.push_back({number, {corners->at(0), corners->at(1), corners->at(2)}});
            } else {
                ++mesh_.unusable[std::format("kind {}", type)];
            }
            if (!part.empty()) mesh_.group(part).elements.push_back(number);
        }
        return true;
    }

    /// Version 4 has a list of numbers. Before, each member had its own line.
    static bool members(const Xml& xml, std::vector<Number>& list) {
        if (xml.children.empty()) {
            const auto numbers = numbers_in(xml.content);
            if (numbers) list.insert(list.end(), numbers->begin(), numbers->end());
            return numbers.has_value();
        }
        return std::ranges::all_of(xml.children, [&](const Xml& child) {
            const auto id = child.attribute("id");
            return read_number(std::string_view(id), list.emplace_back());
        });
    }

    const std::string& file_;
    RawMesh mesh_;
};

std::string list_of(const std::vector<std::int32_t>& numbers) {
    std::string text;
    for (const auto number : numbers) text += std::format("{}{}", text.empty() ? "" : ",", number + 1);
    return text;
}

}  // namespace

Outcome<RawMesh> read_febio(std::string_view data, const std::string& file) {
    return Reader(file).read(data);
}

std::string write_febio(const Mesh& mesh, std::string_view note) {
    std::string text = std::format(
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<!-- {} -->\n<febio_spec version=\"4.0\">\n"
        "<Module type=\"solid\"/>\n<Mesh>\n<Nodes name=\"points\">\n",
        note);
    for (std::size_t i = 0; i < mesh.points.size(); ++i) {
        const auto& p = mesh.points[i];
        text += std::format("<node id=\"{}\">{},{},{}</node>\n", i + 1, p[0], p[1], p[2]);
    }
    text += "</Nodes>\n<Elements type=\"tet4\" name=\"part\">\n";
    for (std::size_t i = 0; i < mesh.tets.size(); ++i) {
        const auto& t = mesh.tets[i];
        text += std::format("<elem id=\"{}\">{},{},{},{}</elem>\n", i + 1, t[0] + 1, t[1] + 1, t[2] + 1,
                            t[3] + 1);
    }
    text += "</Elements>\n";
    for (const auto& region : mesh.regions) {
        const auto name = xml_text(region.name);
        if (!region.points.empty()) {
            text += std::format("<NodeSet name=\"{}\">{}</NodeSet>\n", name, list_of(region.points));
        }
        if (!region.tets.empty()) {
            text += std::format("<ElementSet name=\"{}\">{}</ElementSet>\n", name, list_of(region.tets));
        }
        if (region.faces.empty()) continue;
        text += std::format("<Surface name=\"{}\">\n", name);
        for (std::size_t i = 0; i < region.faces.size(); ++i) {
            const auto& t = region.faces[i];
            text += std::format("<tri3 id=\"{}\">{},{},{}</tri3>\n", i + 1, t[0] + 1, t[1] + 1, t[2] + 1);
        }
        text += "</Surface>\n";
    }
    return text + "</Mesh>\n</febio_spec>\n";
}

}  // namespace matrix::geometry::formats
