#include <algorithm>
#include <limits>

#include "core/geometry/selection/nearest.hpp"
#include "core/geometry/selection/rules.hpp"

namespace matrix::geometry {

Point normal_of(const std::array<Point, 3>& t) {
    const Point across = cross(t[1] - t[0], t[2] - t[0]);
    const double size = length(across);
    return size > 0.0 ? (1.0 / size) * across : Point{};
}

Point nearest_on(const std::array<Point, 3>& t, const Point& p) {
    // Real-Time Collision Detection, C. Ericson, 2005, chapter 5.1.5
    const Point ab = t[1] - t[0], ac = t[2] - t[0], ap = p - t[0];
    const double d1 = dot(ab, ap), d2 = dot(ac, ap);
    if (d1 <= 0.0 && d2 <= 0.0) return t[0];
    const Point bp = p - t[1];
    const double d3 = dot(ab, bp), d4 = dot(ac, bp);
    if (d3 >= 0.0 && d4 <= d3) return t[1];
    const double vc = d1 * d4 - d3 * d2;
    if (vc <= 0.0 && d1 >= 0.0 && d3 <= 0.0) return t[0] + (d1 / (d1 - d3)) * ab;
    const Point cp = p - t[2];
    const double d5 = dot(ab, cp), d6 = dot(ac, cp);
    if (d6 >= 0.0 && d5 <= d6) return t[2];
    const double vb = d5 * d2 - d1 * d6;
    if (vb <= 0.0 && d2 >= 0.0 && d6 <= 0.0) return t[0] + (d2 / (d2 - d6)) * ac;
    const double va = d3 * d6 - d5 * d4;
    if (va <= 0.0 && d4 - d3 >= 0.0 && d5 - d6 >= 0.0) {
        return t[1] + ((d4 - d3) / ((d4 - d3) + (d5 - d6))) * (t[2] - t[1]);
    }
    const double sum = va + vb + vc;
    return sum > 0.0 ? t[0] + (vb / sum) * ab + (vc / sum) * ac : t[0];
}

namespace {

struct Piece {
    std::vector<Point> corners;
    Point middle{};
    Point normal{};     ///< of a face
    double size = 0.0;  ///< area, volume, or 1 for a point
    double width = 0.0;
};

Piece piece_of(std::vector<Point> corners) {
    Piece piece{.corners = std::move(corners)};
    const auto& c = piece.corners;
    piece.middle = middle_of(c);
    if (c.size() == 1) {
        piece.size = 1.0;
    } else {
        const Point across = cross(c[1] - c[0], c[2] - c[0]);
        piece.normal = normal_of({c[0], c[1], c[2]});
        piece.size = c.size() == 3 ? 0.5 * length(across) : std::abs(dot(across, c[3] - c[0])) / 6.0;
        piece.width = c.size() == 3 ? std::sqrt(piece.size) : std::cbrt(piece.size);
    }
    return piece;
}

/// How well `p`, the middle of a piece, lies in another piece.
struct Fit {
    double beside = 0.0;  ///< for a face: sideways out of it. Else the whole distance
    double above = 0.0;   ///< for a face: away from it
    bool looks_alike = true;
};
Fit fit_of(const Piece& p, const Piece& in) {
    if (in.corners.size() != 3) return {length(p.middle - in.middle), 0.0, true};
    const Point away = p.middle - nearest_on({in.corners[0], in.corners[1], in.corners[2]}, p.middle);
    const double above = std::abs(dot(away, in.normal));
    return {std::sqrt(std::max(0.0, dot(away, away) - above * above)), above, dot(p.normal, in.normal) > 0.5};
}

/// Whether the middle of `p` lies in one of the pieces. A new mesh may lie a little above or below the old
/// one, by a part of its element size, but not beside it.
bool lies_in(const Piece& p, const std::vector<Piece>& pieces, double beside) {
    return std::ranges::any_of(pieces, [&](const Piece& in) {
        const Fit fit = fit_of(p, in);
        const double width = std::max(p.width, in.width);
        if (in.corners.size() == 1) return true;  // points are judged below, one by one
        if (in.corners.size() == 4) return fit.beside <= (0.6 + beside) * width;
        return fit.looks_alike && fit.above <= 0.5 * width && fit.beside <= beside * width;
    });
}

/// Boxes around both sets come first, because most of a skin is far away from a region.
struct Box {
    Point low{1e300, 1e300, 1e300}, high{-1e300, -1e300, -1e300};
    void add(const Point& p) {
        for (std::size_t i = 0; i < 3; ++i)
            low[i] = std::min(low[i], p[i]), high[i] = std::max(high[i], p[i]);
    }
    [[nodiscard]] bool holds(const Point& p, double room) const {
        for (std::size_t i = 0; i < 3; ++i) {
            if (p[i] < low[i] - room || p[i] > high[i] + room) return false;
        }
        return true;
    }
};

Matched match_points(const std::vector<Piece>& old, const Selectable& shape) {
    Matched found;
    // The usual distance between points of the new mesh, from its skin.
    double width = 0.0;
    for (const auto& t : shape.skin) {
        width += length(shape.points[static_cast<std::size_t>(t[0])] -
                        shape.points[static_cast<std::size_t>(t[1])]);
    }
    width /= std::max<double>(1.0, static_cast<double>(shape.skin.size()));
    double kept = 0.0;
    for (const auto& piece : old) {
        double distance = std::numeric_limits<double>::infinity();
        std::int32_t best = -1;
        for (std::size_t i = 0; i < shape.points.size(); ++i) {
            const double here = length(shape.points[i] - piece.middle);
            if (here < distance) distance = here, best = static_cast<std::int32_t>(i);
        }
        if (best >= 0 && distance <= width) {
            found.chosen.push_back(best);
            kept += 1.0;
        } else {
            found.lost.push_back(piece.middle);
        }
    }
    std::ranges::sort(found.chosen);
    const auto twice = std::ranges::unique(found.chosen);
    found.chosen.erase(twice.begin(), twice.end());
    found.share = old.empty() ? 0.0 : kept / static_cast<double>(old.size());
    return found;
}

}  // namespace

Matched match_region(const Patch& old, const Selectable& shape) {
    std::vector<Piece> pieces;
    Box box;
    double widest = 0.0;
    for (const auto& corners : old.pieces) {
        pieces.push_back(piece_of(corners));
        for (const auto& corner : corners) box.add(corner);
        widest = std::max(widest, pieces.back().width);
    }
    if (old.kind == RegionKind::kPoints) return match_points(pieces, shape);

    Matched found;
    std::vector<Piece> taken;
    const auto count = old.kind == RegionKind::kFaces ? shape.skin.size() : shape.tets.size();
    for (std::size_t i = 0; i < count; ++i) {
        const auto one = patch_of(shape, old.kind, {static_cast<std::int32_t>(i)}).pieces.front();
        auto piece = piece_of(one);
        if (!box.holds(piece.middle, std::max(widest, piece.width)) || !lies_in(piece, pieces, 0.05))
            continue;
        found.chosen.push_back(static_cast<std::int32_t>(i));
        taken.push_back(std::move(piece));
    }
    double all = 0.0, kept = 0.0;
    std::vector<const Piece*> gaps;
    for (const auto& piece : pieces) {
        all += piece.size;
        // At the edge of the region, a small old face may lie half a new face outside.
        if (lies_in(piece, taken, 0.5)) {
            kept += piece.size;
        } else {
            gaps.push_back(&piece);
        }
    }
    std::ranges::sort(gaps, std::ranges::greater{}, &Piece::size);
    constexpr std::size_t kShown = 5;
    for (std::size_t i = 0; i < std::min(kShown, gaps.size()); ++i) found.lost.push_back(gaps[i]->middle);
    found.share = all > 0.0 ? kept / all : 0.0;
    return found;
}

}  // namespace matrix::geometry
