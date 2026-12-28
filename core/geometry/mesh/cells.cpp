#include "core/geometry/mesh/cells.hpp"

#include "core/geometry/formats/formats.hpp"
#include "core/geometry/import/unit.hpp"

namespace matrix::geometry {

std::vector<std::int32_t> CellMesh::face(std::size_t number) const {
    const auto from = number == 0 ? 0 : ends[number - 1];
    return {corners.begin() + from, corners.begin() + ends[number]};
}

CellSizes measure(const CellMesh& mesh) {
    CellSizes sizes;
    const auto faces = mesh.ends.size();
    sizes.face_middle.resize(faces);
    sizes.face_area.resize(faces);
    std::vector<Point> rough(mesh.count, Point{});  // the mean of the middles of the faces of a cell
    std::vector<double> around(mesh.count, 0.0);
    for (std::size_t f = 0; f < faces; ++f) {
        const auto corners = mesh.face(f);
        const auto at = [&](std::size_t n) { return mesh.points[static_cast<std::size_t>(corners[n])]; };
        Point mean{};
        for (std::size_t n = 0; n < corners.size(); ++n) mean = mean + at(n);
        mean = 1.0 / static_cast<double>(corners.size()) * mean;
        Point area{}, middle{};
        double size = 0.0;
        for (std::size_t n = 0; n < corners.size(); ++n) {
            const auto a = at(n), b = at((n + 1) % corners.size());
            const auto piece = 0.5 * cross(b - a, mean - a);
            const double piece_size = length(piece);
            area = area + piece;
            middle = middle + piece_size / 3.0 * (a + b + mean);
            size += piece_size;
        }
        sizes.face_area[f] = area;
        sizes.face_middle[f] = size > 0.0 ? 1.0 / size * middle : mean;
        for (const auto cell : mesh.cells[f]) {
            if (cell < 0) continue;
            rough[static_cast<std::size_t>(cell)] =
                rough[static_cast<std::size_t>(cell)] + sizes.face_middle[f];
            around[static_cast<std::size_t>(cell)] += 1.0;
        }
    }
    sizes.cell_middle.assign(mesh.count, Point{});
    sizes.cell_volume.assign(mesh.count, 0.0);
    for (std::size_t c = 0; c < mesh.count; ++c) rough[c] = 1.0 / around[c] * rough[c];
    for (std::size_t f = 0; f < faces; ++f) {
        for (std::size_t side = 0; side < 2; ++side) {
            if (mesh.cells[f][side] < 0) continue;
            const auto c = static_cast<std::size_t>(mesh.cells[f][side]);
            const double height = dot(sizes.face_area[f], sizes.face_middle[f] - rough[c]);
            const double volume = (side == 0 ? height : -height) / 3.0;
            sizes.cell_volume[c] += volume;
            sizes.cell_middle[c] =
                sizes.cell_middle[c] + volume * (0.75 * sizes.face_middle[f] + 0.25 * rough[c]);
        }
    }
    for (std::size_t c = 0; c < mesh.count; ++c) {
        sizes.cell_middle[c] = 1.0 / sizes.cell_volume[c] * sizes.cell_middle[c];
    }
    return sizes;
}

Outcome<files::Written> write_vtu(const std::filesystem::path& path, const CellMesh& mesh,
                                  const std::vector<Field>& fields) {
    const units::Unit metre{.factor = 1.0, .offset = 0.0, .dimension = units::kLength, .text = "m"};
    const auto text = formats::write_vtu(mesh, fields, unit_note(metre));
    if (!text) return text.problem();
    return files::write_safely(path, text.value());
}

}  // namespace matrix::geometry
