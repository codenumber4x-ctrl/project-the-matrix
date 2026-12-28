#pragma once

#include <array>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "adapters/contract/job_tool.hpp"
#include "core/commands/command.hpp"
#include "core/geometry/shapes.hpp"
#include "core/validation/study.hpp"
#include "engine/process/process.hpp"

namespace matrix::febio {

using geometry::Point;

/// SI units throughout. FEBio's own names are given for each part.
struct Material {
    double youngs_modulus_Pa = 0.0;  ///< neo-Hookean E
    double poisson_ratio = 0.0;      ///< neo-Hookean v
    double density_kg_m3 = 0.0;
    /// "active fiber stress": stress along the fibres at full activation and best length. 0: no muscle.
    /// It is a force for each area before stretching, as force-length curves are measured.
    double active_stress_Pa = 0.0;
    double activation = 0.0;  ///< 0 to 1, reached at the end of the run
    /// Width of the force-length curve exp(-((stretch - 1)^2) / width), Thelen 2003.
    double force_length_width = 0.45;
    /// For soft tissue. "Mooney-Rivlin" takes the place of neo-Hookean, with the same stiffness when little
    /// is moved. Change of volume is resisted apart from change of shape, so v can be close to 0.5.
    bool keeps_volume = false;
    /// "fiber-exp-linear": resting fibres resist only stretch, with a true stress of
    /// passive_stress_Pa * (exp(passive_growth * (stretch - 1)) - 1). 0: none.
    double passive_stress_Pa = 0.0;
    double passive_growth = 0.0;
    /// "Newtonian viscous solid": resists the speed at which the shape changes. A muscle past its best length
    /// is unstable without it: weaker parts would tear. The slope of Hill's force and speed curve at rest, a
    /// third of (1 + F0 / a) * peak stress / top speed, is a good value.
    double viscosity_Pa_s = 0.0;
};

/// Pairs of time in seconds and share from 0 to 1, with straight lines between them.
using Curve = std::vector<std::array<double, 2>>;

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
    std::vector<Point> fibres;  ///< one for each element. Needed only for active or passive fibres
    Material material;
    std::vector<Move> moves;
    std::vector<Load> loads;
    int steps = 10;
    Json raw = nullptr;       ///< parts in FEBio's own words, see raw.hpp
    Json settings = nullptr;  ///< changed settings of the project, such as {"solver/solid.dtol": 1e-6}
    double seconds = 1.0;
    /// A step is solved when force and movement change by less than this part of their first change.
    double tolerance = 1e-9;
    /// How much of the activation, and of the moves and loads, is there at each time. Empty: it grows evenly
    /// from none at the start to all at the end.
    Curve activation_curve{};
    Curve movement_curve{};
    /// Results are written at exactly these times, and a point from which the run can go on. The last one is
    /// the end. Empty: results only at the end.
    std::vector<double> save_at_s{};
};

/// At one time, for solve() the end of the run.
struct Results {
    double time_s = 0.0;
    std::vector<Point> move_m;                     ///< for each point
    std::vector<Point> reaction_N;                 ///< for each point, zero where nothing holds it
    std::vector<std::array<double, 6>> stress_Pa;  ///< for each element, Cauchy: xx yy zz xy yz xz
    std::vector<double> volume_ratio;              ///< for each element
    std::vector<double> volume_m3;                 ///< for each element, as FEBio finds it after the movement
    double rounding_N = 0.0;                       ///< see below
    double seconds = 0.0;
};

/// Size of the forces that come from rounding alone: FEBio adds each small movement to a place far from
/// zero, and stiffness turns the lost digits into forces. No force below this can be found.
double rounding_N(const Model& model);

/// The .feb file as text.
Outcome<std::string> write_feb(const Model& model, bool every_step = false);

/// What a run needs, estimated from the size of its mesh.
double memory_needed_bytes(double points);
double disk_needed_bytes(double elements);

/// E-MEMORY or E-DISK if this computer, or the disk of `folder`, is too small for a run of this size.
std::optional<Problem> check_room(double points, double elements, std::filesystem::path folder);
/// The same before there is a mesh. The size of the elements may be 0, then it is that of the mesher. The
/// shape or the mesh is read, and its faults are not looked at here.
std::optional<Problem> check_room(const validation::Study& study, const std::filesystem::path& folder);

/// What FEBio says in its last box that is headed ERROR, or else its last line.
std::string message_of(std::string_view log);

/// What can be found in a study before it runs in `folder`: words that FEBio does not know, and too
/// little room here.
std::vector<validation::Mistake> check_study(const validation::Study& study,
                                             const std::filesystem::path& folder);

inline constexpr const char* kModelFile = "model.feb";

/// The three parts of solve(). Writes the model, and removes the results of an earlier run.
std::optional<Problem> write_model(const Model& model, const std::filesystem::path& folder,
                                   bool every_step = false);
/// Runs it, and gives the seconds it took. With `go_on`, from the last moment that was saved in `folder`:
/// E-CHECKPOINT if there is none.
Outcome<double> run_model(const Model& model, const std::filesystem::path& folder,
                          const adapters::Limits& limits, bool go_on);
/// All moments of a run that reached its end.
Outcome<std::vector<Results>> read_moments(const Model& model, const std::filesystem::path& folder);

/// The last time in these messages at which FEBio found an answer. A study lasts 1 s, so it is also the
/// share.
std::optional<double> share_reached(std::string_view messages);

/// Writes, runs, and reads back. Files stay in `folder`, which must exist. Too little memory or disk is
/// found before anything is written.
Outcome<Results> solve(const Model& model, const std::filesystem::path& folder, engine::Seconds limit,
                       int threads = 1);

/// The same, with the results of each step from the start to the end.
Outcome<std::vector<Results>> solve_over_time(const Model& model, const std::filesystem::path& folder,
                                              engine::Seconds limit, int threads = 1);

/// All steps in the folder of solve_over_time, also when it was stopped or is still at work. A last step that
/// was cut is left out.
std::vector<Results> saved_moments(const Model& model, const std::filesystem::path& folder);

/// How one element of a material answers while its volume stays the same.
struct MaterialTest {
    /// Pairs of stretch along the fibres and force for each square metre before stretching.
    std::vector<std::array<double, 2>> stretch;
    /// Pairs of shear and sideways force for each square metre. The fibres are pushed over and get longer.
    std::vector<std::array<double, 2>> shear;
    /// One for each range in which the force falls while the movement grows. There a part can fail or fold by
    /// itself, and a run can stop.
    std::vector<Problem> unstable;
};

/// Pulls, presses, and shears copies of the best element of `part`, between the two stretches and up to the
/// largest shear.
Outcome<MaterialTest> test_material(const Material& material, const geometry::Mesh& part,
                                    std::array<double, 2> stretches, double largest_shear,
                                    const std::filesystem::path& folder, engine::Seconds limit);

}  // namespace matrix::febio
