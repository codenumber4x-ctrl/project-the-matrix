#pragma once

#include <atomic>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "core/geometry/mesh/quality.hpp"
#include "core/geometry/repair/find.hpp"
#include "core/geometry/repair/measure.hpp"

namespace matrix::geometry {

struct MeshOptions {
    double size_m = 0.0;        ///< wanted length of element edges. 0: 1/20 of the shape's diagonal
    double max_change_m = 0.0;  ///< how far the skin may move. 0: 1/1000 of the diagonal
    int cores = 1;
    double limit_s = 600.0;                    ///< for all tries together
    std::map<std::string, std::string> own{};  ///< settings of the mesher itself, by its own names
    const std::atomic<bool>* stop = nullptr;   ///< ends the work when it becomes true
};

/// Fills a surface with elements. The mesher is handed in, because the core knows no outside tool.
using Mesher = std::function<Outcome<Mesh>(const Surface&, const MeshOptions&)>;

/// One setting of a mesher, for forms and help.
struct MesherSetting {
    std::string name;
    std::string kind;      ///< flag, number, whole, choice, or path
    std::string standard;  ///< what we use if nothing is said. Empty: the mesher's own standard
    std::string help;
};
struct MesherInfo {
    std::string name;   ///< as typed, such as ftetwild
    std::string label;  ///< as shown
    std::vector<MesherSetting> settings;
    Mesher mesh;
};

/// Another mesher needs one entry here. An adapter adds it when the program starts.
void add_mesher(MesherInfo info);
const std::vector<MesherInfo>& meshers();
/// The first one if the name is empty. E-INPUT names the ones there are.
Outcome<MesherInfo> find_mesher(const std::string& name);

struct MeshedShape {
    Mesh mesh;
    MeshOptions used;
    Quality quality;
    SurfaceReport before;                  ///< the shape as it was read
    std::vector<Problem> before_problems;  ///< what is wrong with it. It is meshed all the same
    Change change;                         ///< from the shape to the skin of the mesh
    int tries = 0;
};

/// Meshes a surface and checks the result. A mesh with more pieces than the shape is made again, up to three
/// times, because fTetWild gives another mesh each time. Pieces of the shape that are smaller than one
/// element do not count: scans hold invisible specks, and a speck in the mesh would be a loose body for a
/// solver. E-MESH if the result is another body than the shape, see find_strays.
Outcome<MeshedShape> make_mesh(const Surface& surface, const MeshOptions& options, const Mesher& mesher);

/// A mesh is refused if its volume changed by more than 5 %, or its skin moved more than ten times the
/// allowed distance and more than one element, because the last bit of a thin tip may be lost. The volume of
/// a shape with holes is not exact, and its doubt is added to the 5 %.
std::optional<Problem> find_strays(const Change& change, double max_change_m, double volume_doubt = 0.0,
                                   double size_m = 0.0);

/// Faults of the shape that the mesher worked around, and places where the skin moved far. The mesh is good
/// all the same, but nobody would see them.
std::vector<Problem> warnings_of(const MeshedShape& made);

}  // namespace matrix::geometry
