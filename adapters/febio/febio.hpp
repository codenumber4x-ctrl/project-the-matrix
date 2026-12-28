#pragma once

#include <array>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "core/commands/command.hpp"
#include "core/geometry/shapes.hpp"
#include "engine/process/process.hpp"

namespace matrix::febio {

using geometry::Point;

/// SI units throughout. FEBio's own names are given for each part.
struct Material {
    double youngs_modulus_Pa = 0.0;  ///< neo-Hookean E
    double poisson_ratio = 0.0;      ///< neo-Hookean v
    double density_kg_m3 = 0.0;
    /// "active fiber stress": stress along the fibres at full activation and best length. 0: no muscle.
    double active_stress_Pa = 0.0;
    double activation = 0.0;  ///< 0 to 1, reached at the end of the run
    /// Width of the force-length curve exp(-((stretch - 1)^2) / width), Thelen 2003.
    double force_length_width = 0.45;
};

/// Points that are moved by a given distance. A hold is a move of zero.
struct Move {
    std::vector<std::int32_t> points;
    std::vector<Point> distance_m;  ///< one for each point
};

/// A force shared equally by some points.
struct Load {
    std::vector<std::int32_t> points;
    Point force_N{};
};

struct Model {
    geometry::Mesh mesh;
    std::vector<Point> fibres;  ///< one for each element. Needed only when active_stress_Pa > 0
    Material material;
    std::vector<Move> moves;
    std::vector<Load> loads;
    int steps = 10;
    Json raw = nullptr;       ///< parts in FEBio's own words, see raw.hpp
    Json settings = nullptr;  ///< changed settings of the project, such as {"solver/solid.dtol": 1e-6}
};

/// At the end of the run.
struct Results {
    std::vector<Point> move_m;                     ///< for each point
    std::vector<Point> reaction_N;                 ///< for each point, zero where nothing holds it
    std::vector<std::array<double, 6>> stress_Pa;  ///< for each element, Cauchy: xx yy zz xy yz xz
    std::vector<double> volume_ratio;              ///< for each element
    double rounding_N = 0.0;                       ///< see below
    double seconds = 0.0;
};

/// Size of the forces that come from rounding alone: FEBio adds each small movement to a place far from
/// zero, and stiffness turns the lost digits into forces. No force below this can be found.
double rounding_N(const Model& model);

/// The .feb file as text.
Outcome<std::string> write_feb(const Model& model);

/// What FEBio says in its last box that is headed ERROR, or else its last line.
std::string message_of(std::string_view log);

/// Writes, runs, and reads back. Files stay in `folder`, which must exist.
Outcome<Results> solve(const Model& model, const std::filesystem::path& folder, engine::Seconds limit,
                       int threads = 1);

}  // namespace matrix::febio
