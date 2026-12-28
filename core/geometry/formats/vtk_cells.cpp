#include "core/geometry/formats/vtk_cells.hpp"

#include <map>
#include <set>

#include "core/geometry/formats/formats.hpp"
#include "core/geometry/formats/text.hpp"

namespace matrix::geometry::formats {
namespace {

std::string name_of(int kind) {
    static const std::map<int, std::string> names{{9, "4-sided faces"},       {8, "4-sided faces"},
                                                  {11, "8 corners (voxels)"}, {12, "8 corners (hexahedra)"},
                                                  {13, "6 corners (wedges)"}, {14, "5 corners (pyramids)"},
                                                  {22, "6-point triangles"},  {24, "10-point tetrahedra"},
                                                  {25, "20-point hexahedra"}, {6, "strips of triangles"}};
    const auto found = names.find(kind);
    return found == names.end() ? std::format("VTK's kind {}", kind) : found->second;
}

/// Rows of 0 and 1 that we wrote, and rows of a few whole numbers, as other programs mark materials.
void add_groups(RawMesh& raw, const VtkArray& array, Number first, const std::vector<bool>& used,
                bool on_points) {
    if (array.width != 1 || array.values.size() != used.size()) return;
    const auto add = [&](const std::string& name, std::size_t i) {
        if (!used[i]) return;
        auto& group = raw.group(name);
        (on_points ? group.points : group.elements).push_back(first + static_cast<Number>(i));
    };
    if (array.name.starts_with(kRegion)) {
        for (std::size_t i = 0; i < array.values.size(); ++i) {
            if (array.values[i] != 0.0) add(array.name.substr(kRegion.size()), i);
        }
        return;
    }
    constexpr std::size_t most_materials = 256;  // more are numbers of cells, not groups
    const std::set<double> different(array.values.begin(), array.values.end());
    if (on_points || !array.whole || different.size() < 2 || different.size() > most_materials) return;
    for (std::size_t i = 0; i < array.values.size(); ++i) {
        add(std::format("{} {}", array.name, array.values[i]), i);
    }
}

}  // namespace

std::optional<Problem> add_piece(RawMesh& raw, const VtkPiece& piece, const std::string& file) {
    if (piece.points.size() % 3 != 0 || piece.ends.size() != piece.kinds.size()) {
        return damaged(file, "its lists do not have the same length");
    }
    const auto first_point = static_cast<Number>(raw.nodes.size());
    const auto point_count = piece.points.size() / 3;
    for (std::size_t i = 0; i < point_count; ++i) {
        raw.nodes.push_back({first_point + static_cast<Number>(i),
                             {{piece.points[3 * i], piece.points[3 * i + 1], piece.points[3 * i + 2]}}});
    }
    const auto first_cell = std::max(raw.tets.empty() ? 0 : raw.tets.back().number + 1,
                                     raw.triangles.empty() ? 0 : raw.triangles.back().number + 1);
    std::vector<bool> used(piece.ends.size(), false);
    double start = 0.0;
    for (std::size_t i = 0; i < piece.ends.size(); ++i) {
        const double end = piece.ends[i];
        if (!(end >= start && end <= static_cast<double>(piece.corners.size()))) {
            return damaged(file, std::format("cell {} is not complete", i));
        }
        const auto from = static_cast<std::size_t>(start), count = static_cast<std::size_t>(end) - from;
        start = end;
        for (std::size_t c = from; c < from + count; ++c) {
            if (!(piece.corners[c] >= 0.0 && piece.corners[c] < static_cast<double>(point_count))) {
                return damaged(file, std::format("cell {} names a point that does not exist", i));
            }
        }
        const auto corner = [&](std::size_t c) {
            return first_point + static_cast<Number>(piece.corners[from + c]);
        };
        const auto number = first_cell + static_cast<Number>(i);
        const int kind = static_cast<int>(piece.kinds[i]);
        if ((kind == kVtkTet && count != 4) || (kind == kVtkTriangle && count != 3) ||
            (kind == kVtkPolygon && count < 3)) {
            return damaged(file, std::format("cell {} has {} corners", i, count));
        }
        used[i] = kind == kVtkTet || kind == kVtkTriangle || kind == kVtkPolygon;
        if (kind == kVtkTet) {
            raw.tets.push_back({number, {corner(0), corner(1), corner(2), corner(3)}});
        } else if (kind == kVtkTriangle || kind == kVtkPolygon) {
            for (std::size_t c = 2; c < count; ++c) {
                raw.triangles.push_back({number, {corner(0), corner(c - 1), corner(c)}});
            }
        } else if (kind >= 0 && kind <= 4) {
            ++raw.left_out[kind < 3 ? "single points" : "lines"];
        } else {
            ++raw.unusable[name_of(kind)];
        }
    }
    const std::vector<bool> every_point(point_count, true);
    for (const auto& array : piece.on_points) add_groups(raw, array, first_point, every_point, true);
    for (const auto& array : piece.on_cells) add_groups(raw, array, first_cell, used, false);
    return std::nullopt;
}

}  // namespace matrix::geometry::formats
