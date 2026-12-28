// A tiny mesher, only for tests: it cuts the inside of a shape into cubes, and each cube into six elements.
#include "adapters/contract/mesher.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <map>

namespace matrix::adapters {
namespace {

using geometry::Point;
using Place = std::array<int, 3>;

/// The heights at which the line up from (x, y) goes through the surface.
std::vector<double> crossings(const geometry::Surface& surface, double x, double y) {
    std::vector<double> heights;
    for (const auto& triangle : surface.triangles) {
        const auto& a = surface.points[static_cast<std::size_t>(triangle[0])];
        const auto& b = surface.points[static_cast<std::size_t>(triangle[1])];
        const auto& c = surface.points[static_cast<std::size_t>(triangle[2])];
        const double all = (b[0] - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (b[1] - a[1]);
        const double u = ((x - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (y - a[1])) / all;
        const double v = ((b[0] - a[0]) * (y - a[1]) - (x - a[0]) * (b[1] - a[1])) / all;
        if (u >= 0.0 && v >= 0.0 && u + v <= 1.0) {
            heights.push_back(a[2] + u * (b[2] - a[2]) + v * (c[2] - a[2]));
        }
    }
    std::ranges::sort(heights);
    return heights;
}

class Cubes {
  public:
    Cubes(const Point& low, double size) : low_(low), size_(size) {}

    /// Six elements around the diagonal from the first to the last corner.
    void add(const Place& cube) {
        static constexpr std::array<std::array<int, 3>, 6> orders{
            {{0, 1, 2}, {1, 2, 0}, {2, 0, 1}, {0, 2, 1}, {1, 0, 2}, {2, 1, 0}}};
        for (std::size_t i = 0; i < orders.size(); ++i) {
            std::array<std::int32_t, 4> tet{};
            auto corner = cube;
            tet[0] = number_of(corner);
            for (std::size_t step = 0; step < 3; ++step) {
                ++corner[static_cast<std::size_t>(orders[i][step])];
                tet[step + 1] = number_of(corner);
            }
            if (i >= 3) std::swap(tet[1], tet[2]);  // these would be inside out
            mesh.tets.push_back(tet);
        }
    }
    geometry::Mesh mesh;

  private:
    std::int32_t number_of(const Place& corner) {
        const auto [found, is_new] = numbers_.try_emplace(corner, static_cast<std::int32_t>(numbers_.size()));
        if (is_new) {
            mesh.points.push_back(
                {low_[0] + size_ * corner[0], low_[1] + size_ * corner[1], low_[2] + size_ * corner[2]});
        }
        return found->second;
    }
    Point low_;
    double size_;
    std::map<Place, std::int32_t> numbers_;
};

class StandInMesher : public Mesher {
  public:
    [[nodiscard]] std::string name() const override { return "stand-in-mesher"; }
    [[nodiscard]] std::string label() const override { return "the stand-in"; }
    [[nodiscard]] std::string how_to_get() const override { return "cmake --build --preset release"; }
    [[nodiscard]] Outcome<std::filesystem::path> program() const override { return std::filesystem::path(); }
    [[nodiscard]] std::vector<geometry::MesherSetting> settings() const override {
        return {{"finer", "whole", "1", "Cuts the size of the cubes by this number"}};
    }
    [[nodiscard]] Outcome<geometry::Mesh> mesh(const geometry::Surface& surface,
                                               const geometry::MeshOptions& options) const override {
        if (options.stop != nullptr && *options.stop) return Problem{"E-TOOL", "Stopped", "Run it again"};
        double size = options.size_m;
        for (const auto& [name, value] : options.own) {
            if (name != "finer") {
                return Problem{"E-INPUT", "The stand-in has no setting " + name, "Use finer"};
            }
            size /= std::stoi(value);
        }
        const auto report = geometry::find_problems(surface);
        if (surface.triangles.empty()) return Problem{"E-SHAPE", "The shape is empty", "Choose another"};
        Cubes cubes(report.low, size);
        const auto count = [&](std::size_t axis) {
            return static_cast<int>(std::ceil((report.high[axis] - report.low[axis]) / size));
        };
        for (int x = 0; x < count(0); ++x) {
            for (int y = 0; y < count(1); ++y) {
                const auto heights =
                    crossings(surface, report.low[0] + (x + 0.5) * size, report.low[1] + (y + 0.5) * size);
                for (int z = 0; z < count(2); ++z) {
                    const double middle = report.low[2] + (z + 0.5) * size;
                    const auto below = std::ranges::lower_bound(heights, middle) - heights.begin();
                    if (below % 2 == 1) cubes.add({x, y, z});
                }
            }
        }
        if (cubes.mesh.tets.empty()) return Problem{"E-MESH", "No cube fits in", "Use smaller elements"};
        return std::move(cubes.mesh);
    }
};

const bool added = [] {
    add_mesher(std::make_shared<const StandInMesher>());
    return true;
}();

}  // namespace
}  // namespace matrix::adapters
