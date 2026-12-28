#pragma once

#include <array>
#include <deque>
#include <map>
#include <string>
#include <vector>

#include "core/errors/outcome.hpp"
#include "core/geometry/shapes.hpp"

namespace matrix::geometry::formats {

using Number = long long;  ///< as written in a file. Files may leave numbers out, and start anywhere

/// What a mesh file says, before anything is checked. Every format is read into this, so that all of them
/// refuse and report the same things.
struct RawMesh {
    struct Node {
        Number number;
        Point place;
    };
    template <std::size_t Corners>
    struct Element {
        Number number;
        std::array<Number, Corners> corners;
    };
    /// A named group, by the numbers of the file.
    struct Group {
        std::string name;
        std::vector<Number> elements;  ///< with four or three corners
        std::vector<Number> points;
        std::vector<std::array<Number, 3>> faces;
        std::vector<std::pair<Number, int>> sides;  ///< element, and its corner opposite the side, from 0
    };

    std::vector<Node> nodes;
    std::vector<Element<4>> tets;
    std::vector<Element<3>> triangles;
    std::deque<Group> groups;                     ///< a deque, so that references stay good
    std::map<std::string, std::size_t> unusable;  ///< solids and faces of other kinds, with their count
    std::map<std::string, std::size_t> left_out;  ///< what no solver of ours needs, such as lines

    Group& group(const std::string& name);
};

/// Checks the numbers and gives a mesh in the file's own unit. Refuses elements of other kinds.
Outcome<Mesh> to_mesh(const RawMesh& raw, const std::string& file);

/// The triangles of a file that holds no solid elements.
Outcome<Surface> to_surface(const RawMesh& raw, const std::string& file);

/// Corners of an element in the order of a face seen from outside, by the corner opposite to it.
inline constexpr std::array<std::array<std::size_t, 3>, 4> kSides{
    {{1, 2, 3}, {2, 0, 3}, {0, 1, 3}, {0, 2, 1}}};

}  // namespace matrix::geometry::formats
