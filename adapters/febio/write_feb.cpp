#include <algorithm>
#include <cmath>
#include <format>
#include <iterator>
#include <limits>
#include <numbers>
#include <string_view>

#include "adapters/catalogue/catalogue.hpp"
#include "adapters/febio/adapter.hpp"
#include "adapters/febio/febio.hpp"
#include "adapters/febio/raw.hpp"
#include "core/geometry/mesh/quality.hpp"

namespace matrix::febio {
namespace {

constexpr std::array<char, 3> axes{'x', 'y', 'z'};

Problem wrong(std::string text, std::string fix) { return {"E-INPUT", std::move(text), std::move(fix)}; }

bool finite(const Point& p) {
    return std::ranges::all_of(p, [](double value) { return std::isfinite(value); });
}

std::optional<Problem> check_material(const Material& material) {
    // Written so that "not a number" fails too.
    if (!(material.youngs_modulus_Pa > 0.0) || !std::isfinite(material.youngs_modulus_Pa)) {
        return wrong(std::format("Young's modulus is {} Pa", material.youngs_modulus_Pa),
                     "Give a value above 0");
    }
    if (!(material.poisson_ratio > -1.0 && material.poisson_ratio < 0.5)) {
        return wrong(std::format("Poisson's ratio is {}", material.poisson_ratio),
                     "Give a value above -1 and below 0.5");
    }
    if (!(material.density_kg_m3 >= 0.0) || !std::isfinite(material.density_kg_m3)) {
        return wrong(std::format("Density is {} kg/m3", material.density_kg_m3), "Give 0 or more");
    }
    if (!(material.active_stress_Pa >= 0.0) || !std::isfinite(material.active_stress_Pa)) {
        return wrong(std::format("Active stress is {} Pa", material.active_stress_Pa), "Give 0 or more");
    }
    if (!(material.activation >= 0.0 && material.activation <= 1.0)) {
        return wrong(std::format("Activation is {}", material.activation), "Give a value from 0 to 1");
    }
    if (!(material.force_length_width > 0.0) || !std::isfinite(material.force_length_width)) {
        return wrong(std::format("Width of the force-length curve is {}", material.force_length_width),
                     "Give a value above 0");
    }
    if (!(material.passive_stress_Pa >= 0.0) || !std::isfinite(material.passive_stress_Pa)) {
        return wrong(std::format("Passive stress is {} Pa", material.passive_stress_Pa), "Give 0 or more");
    }
    if (!(material.passive_growth >= 0.0) || !std::isfinite(material.passive_growth)) {
        return wrong(std::format("Growth of the passive stress is {}", material.passive_growth),
                     "Give 0 or more");
    }
    if (!(material.viscosity_Pa_s >= 0.0) || !std::isfinite(material.viscosity_Pa_s)) {
        return wrong(std::format("Viscosity is {} Pa s", material.viscosity_Pa_s), "Give 0 or more");
    }
    return std::nullopt;
}

bool has_fibres(const Material& material) {
    return material.active_stress_Pa > 0.0 || material.passive_stress_Pa > 0.0;
}

std::optional<Problem> check_curve(const Curve& curve, std::string_view what) {
    for (std::size_t i = 0; i < curve.size(); ++i) {
        const auto [time, share] = curve[i];
        if (!std::isfinite(time) || (i > 0 && !(time > curve[i - 1][0]))) {
            return wrong(std::format("The times of the {} curve do not rise", what),
                         "Give each point a later time than the one before");
        }
        if (!(share >= 0.0 && share <= 1.0)) {
            return wrong(std::format("The {} curve has the share {}", what, share),
                         "Give shares from 0 to 1");
        }
    }
    return std::nullopt;
}

/// Which points belong to at least one element.
Outcome<std::vector<bool>> check_mesh(const geometry::Mesh& mesh) {
    const auto place = [&](std::int32_t i) { return mesh.points[static_cast<std::size_t>(i)]; };
    if (mesh.points.empty() || mesh.tets.empty()) return wrong("The mesh is empty", "Make a mesh first");
    for (std::size_t i = 0; i < mesh.points.size(); ++i) {
        if (!finite(mesh.points[i])) {
            return wrong(std::format("Mesh point {} has no real place", i), "Mesh the shape again");
        }
    }
    if (!mesh.middles.empty() && mesh.middles.size() != mesh.tets.size()) {
        return wrong("Some elements have middle points and others do not", "Give them to all or to none");
    }
    std::vector<bool> used(mesh.points.size(), false);
    const auto use = [&](std::int32_t point) {
        if (point < 0 || static_cast<std::size_t>(point) >= mesh.points.size()) return false;
        used[static_cast<std::size_t>(point)] = true;
        return true;
    };
    for (std::size_t i = 0; i < mesh.tets.size(); ++i) {
        if (!std::ranges::all_of(mesh.tets[i], use) ||
            (!mesh.middles.empty() && !std::ranges::all_of(mesh.middles[i], use))) {
            return wrong(std::format("Element {} names a point that does not exist", i),
                         "Mesh the shape again");
        }
        if (!(geometry::volume_of(mesh, i) > 0.0)) {
            return Problem{"E-MESH", std::format("Element {} is flat or inside out", i),
                           "Mesh again, or use another mesher"};
        }
        for (std::size_t e = 0; !mesh.middles.empty() && e < geometry::tet_edges.size(); ++e) {
            const Point a = place(mesh.tets[i][geometry::tet_edges[e][0]]);
            const Point b = place(mesh.tets[i][geometry::tet_edges[e][1]]);
            // Beyond a quarter of the edge, an element can fold over itself.
            if (geometry::length(place(mesh.middles[i][e]) - 0.5 * (a + b)) >
                0.25 * geometry::length(b - a)) {
                return Problem{"E-MESH", std::format("A middle point of element {} is far from its edge", i),
                               "Make the middle points again"};
            }
        }
    }
    return used;
}

std::optional<Problem> check_points(const std::vector<std::int32_t>& points, const std::vector<bool>& used,
                                    std::vector<bool>& named, std::string_view what) {
    for (const auto point : points) {
        const auto i = static_cast<std::size_t>(point);
        if (point < 0 || i >= used.size()) {
            return wrong(std::format("A {} names point {}, which does not exist", what, point),
                         std::format("Use numbers from 0 to {}", used.size() - 1));
        }
        if (!used[i]) {
            return wrong(std::format("A {} names point {}, which belongs to no element", what, point),
                         "Choose points of the solid");
        }
        if (named[i]) {
            return wrong(std::format("Point {} is named twice in a {}", point, what), "Name each point once");
        }
        named[i] = true;
    }
    return std::nullopt;
}

/// A solid with fewer than three held points, or with all of them on one line, can still turn.
bool can_still_turn(const geometry::Mesh& mesh, const std::vector<bool>& held) {
    std::vector<Point> places;
    for (std::size_t i = 0; i < held.size(); ++i) {
        if (held[i]) places.push_back(mesh.points[i]);
    }
    if (places.size() < 3) return true;
    const auto far =
        std::ranges::max(places, {}, [&](const Point& p) { return geometry::length(p - places[0]); });
    const Point line = far - places[0];
    const double reach = geometry::length(line);
    if (reach == 0.0) return true;
    return std::ranges::all_of(places, [&](const Point& p) {
        return geometry::length(geometry::cross(p - places[0], line)) <= 1e-9 * reach * reach;
    });
}

std::optional<Problem> check(const Model& model) {
    if (auto problem = check_material(model.material)) return problem;
    const auto used = check_mesh(model.mesh);
    if (!used) return used.problem();
    if (model.steps < 1) return wrong(std::format("Steps is {}", model.steps), "Give 1 or more");
    if (!(model.seconds > 0.0) || !std::isfinite(model.seconds)) {
        return wrong(std::format("The run lasts {} s", model.seconds), "Give a time above 0");
    }
    if (!(model.tolerance > 0.0 && model.tolerance <= 0.01)) {
        return wrong(std::format("The tolerance is {}", model.tolerance),
                     "Give a value above 0 and up to 0.01");
    }
    if (auto problem = check_curve(model.activation_curve, "activation")) return problem;
    if (auto problem = check_curve(model.movement_curve, "movement")) return problem;

    if (has_fibres(model.material)) {
        if (model.fibres.size() != model.mesh.tets.size()) {
            return wrong(std::format("There are {} fibre directions for {} elements", model.fibres.size(),
                                     model.mesh.tets.size()),
                         "Give one direction for each element");
        }
        for (std::size_t i = 0; i < model.fibres.size(); ++i) {
            if (!finite(model.fibres[i]) || std::abs(geometry::length(model.fibres[i]) - 1.0) > 1e-6) {
                return wrong(std::format("The fibre direction of element {} is not a unit vector", i),
                             "Give directions of length 1");
            }
        }
    }

    // One list for all moves, because a point cannot go to two places.
    std::vector<bool> held(model.mesh.points.size(), false);
    for (const auto& move : model.moves) {
        if (move.points.empty()) return wrong("A move names no points", "Choose points, or remove the move");
        if (move.points.size() != move.distance_m.size()) {
            return wrong(std::format("A move has {} points and {} distances", move.points.size(),
                                     move.distance_m.size()),
                         "Give one distance for each point");
        }
        if (auto problem = check_points(move.points, used.value(), held, "move")) return problem;
        if (!std::ranges::all_of(move.distance_m, finite)) {
            return wrong("A move has a distance that is not a number", "Give distances in metres");
        }
    }
    if (can_still_turn(model.mesh, held)) {
        return wrong("The solid is free to fly away or turn",
                     "Hold at least three points that are not on one line");
    }
    for (const auto& load : model.loads) {
        if (load.points.empty()) return wrong("A load names no points", "Choose points, or remove the load");
        std::vector<bool> named(model.mesh.points.size(), false);
        if (auto problem = check_points(load.points, used.value(), named, "load")) return problem;
        if (!finite(load.force_N)) return wrong("A load is not a number", "Give the force in newtons");
    }
    return std::nullopt;
}

/// A direction that is well away from the fibre. FEBio needs it to build three axes.
Point beside(const Point& fibre) {
    std::size_t smallest = 0;
    for (std::size_t i = 1; i < 3; ++i) {
        if (std::abs(fibre[i]) < std::abs(fibre[smallest])) smallest = i;
    }
    Point other{};
    other[smallest] = 1.0;
    return other;
}

/// Builds the text. All names in it are our own, so no user text needs escaping.
class Text {
  public:
    template <class... Values>
    void add(std::format_string<Values...> format, Values&&... values) {
        std::format_to(std::back_inserter(text_), format, std::forward<Values>(values)...);
    }
    void add_node_set(std::string_view name, const std::vector<std::int32_t>& points) {
        add("<NodeSet name=\"{}\">", name);
        for (std::size_t i = 0; i < points.size(); ++i) add("{}{}", i == 0 ? "" : ",", points[i] + 1);
        add("</NodeSet>\n");
    }
    [[nodiscard]] std::string take() { return std::move(text_); }

  private:
    std::string text_;
};

/// The material without its fibres. `tag` is the name of its box in the file, and `bulk_Pa` its share of the
/// resistance to a change of volume.
void add_solid(Text& text, const Material& material, std::string_view tag, double bulk_Pa) {
    const double E = material.youngs_modulus_Pa, v = material.poisson_ratio;
    text.add("<{} type=\"{}\">", tag, material.keeps_volume ? "Mooney-Rivlin" : "neo-Hookean");
    if (material.density_kg_m3 > 0.0) text.add("<density>{}</density>", material.density_kg_m3);
    if (material.keeps_volume) {
        text.add("<c1>{}</c1><c2>0</c2><k>{}</k>", 0.25 * E / (1.0 + v), bulk_Pa);
    } else {
        text.add("<E>{}</E><v>{}</v>", E, v);
    }
    text.add("</{}>\n", tag.substr(0, tag.find(' ')));
}

void add_material(Text& text, const Material& material) {
    const bool active = material.active_stress_Pa > 0.0, passive = material.passive_stress_Pa > 0.0;
    double bulk_Pa = material.youngs_modulus_Pa / (3.0 * (1.0 - 2.0 * material.poisson_ratio));
    text.add("<Material>\n");
    if (active || passive || material.viscosity_Pa_s > 0.0) {
        // Not an "uncoupled solid mixture": its viscous part tells the solver half of its true stiffness, so
        // that runs hardly settle. FEBio wants a k above 0 in each uncoupled part, so they share it.
        bulk_Pa /= 1.0 + active + passive;
        std::string bulk;
        if (material.keeps_volume) bulk = std::format("<k>{}</k>", bulk_Pa);
        const std::string_view kind = material.keeps_volume ? "uncoupled " : "";
        // The fibres come as element data. FEBio gives them to the mixture, and its parts inherit them.
        text.add("<material id=\"1\" name=\"solid\" type=\"solid mixture\">\n");
        if (material.density_kg_m3 > 0.0) text.add("<density>{}</density>\n", material.density_kg_m3);
        add_solid(text, material, "solid", bulk_Pa);
        if (active) {
            // FEBio wants the true stress. A stretched fibre is thinner, so the force is multiplied by x.
            text.add(
                "<solid type=\"{}active fiber stress\">{}<smax>{}</smax><activation "
                "lc=\"2\">{}</activation>"
                "<stl type=\"math\"><math>x*exp(-((x-1)^2)/{})</math></stl></solid>\n",
                kind, bulk, material.active_stress_Pa, material.activation, material.force_length_width);
        }
        if (passive) {
            // It becomes straight at lambda, which no fibre reaches. FEBio crashes when the fibre is left
            // out.
            text.add(
                "<solid type=\"{}fiber-exp-linear\">{}<c3>{}</c3><c4>{}</c4><c5>0</c5><lambda>10</lambda>"
                "<fiber type=\"vector\">1,0,0</fiber>"
                "</solid>\n",
                kind, bulk, material.passive_stress_Pa, material.passive_growth);
        }
        if (material.viscosity_Pa_s > 0.0) {
            text.add("<solid type=\"Newtonian viscous solid\"><kappa>0</kappa><mu>{}</mu></solid>\n",
                     material.viscosity_Pa_s);
        }
        text.add("</material>\n");
    } else {
        add_solid(text, material, "material id=\"1\" name=\"solid\"", bulk_Pa);
    }
    text.add("</Material>\n");
}

void add_mesh(Text& text, const Model& model) {
    text.add("<Mesh>\n<Nodes name=\"points\">\n");
    for (std::size_t i = 0; i < model.mesh.points.size(); ++i) {
        const auto& p = model.mesh.points[i];
        text.add("<node id=\"{}\">{},{},{}</node>\n", i + 1, p[0], p[1], p[2]);
    }
    const bool curved = !model.mesh.middles.empty();
    text.add("</Nodes>\n<Elements type=\"{}\" name=\"part\">\n", curved ? "tet10" : "tet4");
    for (std::size_t i = 0; i < model.mesh.tets.size(); ++i) {
        const auto& t = model.mesh.tets[i];
        text.add("<elem id=\"{}\">{},{},{},{}", i + 1, t[0] + 1, t[1] + 1, t[2] + 1, t[3] + 1);
        if (curved) {
            for (const auto middle : model.mesh.middles[i]) text.add(",{}", middle + 1);
        }
        text.add("</elem>\n");
    }
    text.add("</Elements>\n");
    for (std::size_t i = 0; i < model.moves.size(); ++i) {
        text.add_node_set(std::format("move{}", i), model.moves[i].points);
    }
    for (std::size_t i = 0; i < model.loads.size(); ++i) {
        text.add_node_set(std::format("load{}", i), model.loads[i].points);
    }
    text.add("</Mesh>\n<MeshDomains><SolidDomain name=\"part\" mat=\"solid\"/></MeshDomains>\n");
}

void add_mesh_data(Text& text, const Model& model) {
    text.add("<MeshData>\n");
    if (has_fibres(model.material)) {
        // Not <mat_axis type="map">: FEBio 4.13 accepts that, but then ignores the directions.
        text.add("<ElementData type=\"mat_axis\" elem_set=\"part\">\n");
        for (std::size_t i = 0; i < model.fibres.size(); ++i) {
            const Point a = model.fibres[i], d = beside(a);
            text.add("<elem lid=\"{}\"><a>{},{},{}</a><d>{},{},{}</d></elem>\n", i + 1, a[0], a[1], a[2],
                     d[0], d[1], d[2]);
        }
        text.add("</ElementData>\n");
    }
    for (std::size_t i = 0; i < model.moves.size(); ++i) {
        for (std::size_t axis = 0; axis < 3; ++axis) {
            text.add("<NodeData name=\"move{0}{1}\" node_set=\"move{0}\" data_type=\"scalar\">\n", i,
                     axes[axis]);
            for (std::size_t j = 0; j < model.moves[i].points.size(); ++j) {
                text.add("<node lid=\"{}\">{}</node>\n", j + 1, model.moves[i].distance_m[j][axis]);
            }
            text.add("</NodeData>\n");
        }
    }
    text.add("</MeshData>\n");
}

void add_curve(Text& text, int id, const Curve& curve, double seconds) {
    text.add(
        "<load_controller id=\"{}\" type=\"loadcurve\"><interpolate>LINEAR</interpolate>"
        "<extend>CONSTANT</extend><points>",
        id);
    for (const auto& [time, share] : curve.empty() ? Curve{{0.0, 0.0}, {seconds, 1.0}} : curve) {
        text.add("<pt>{},{}</pt>", time, share);
    }
    text.add("</points></load_controller>\n");
}

/// FEBio stops exactly at the times of the curve that belongs to its longest step. Curves must be numbered
/// without a gap, so this one comes after those of the user.
Outcome<std::string> add_save_times(std::string feb, const std::vector<double>& times, double step) {
    constexpr std::string_view mark = "<load_controller ", longest = "<dtmax>";
    int curves = 0;
    for (auto at = feb.find(mark); at != std::string::npos; at = feb.find(mark, at + 1)) ++curves;
    Curve curve{{0.0, step}};
    for (const double time : times) curve.push_back({time, step});
    Text text;
    add_curve(text, curves + 1, curve, times.back());
    const auto end = feb.find("</LoadData>");
    const auto place = feb.find(longest);
    if (place == std::string::npos || end == std::string::npos) {
        return Problem{"E-INPUT", "The study says when to save, and gives a curve for dtmax too",
                       "Remove one of them"};
    }
    feb.insert(end, text.take());
    return feb.replace(place, longest.size(), std::format("<dtmax lc=\"{}\">", curves + 1));
}

}  // namespace

double rounding_N(const Model& model) {
    const double v = model.material.poisson_ratio;
    const double stiffness_Pa = model.material.youngs_modulus_Pa * (1.0 - v) / ((1.0 + v) * (1.0 - 2.0 * v));
    double farthest_m = 0.0;
    for (const auto& p : model.mesh.points) farthest_m = std::max(farthest_m, geometry::length(p));
    const double volume_m3 = geometry::check_quality(model.mesh).volume_m3;
    const double edge_m = std::cbrt(6.0 * std::numbers::sqrt2 * volume_m3 /
                                    static_cast<double>(model.mesh.tets.size()));  // of a regular element
    // A femur and a biceps at rest left a quarter of this.
    return 2.0 * std::sqrt(static_cast<double>(model.mesh.points.size())) *
           std::numeric_limits<double>::epsilon() * stiffness_Pa * farthest_m * edge_m;
}

Outcome<std::string> write_feb(const Model& model, bool every_step) {
    if (auto problem = check(model)) return *problem;

    Text text;
    text.add(
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<febio_spec version=\"4.0\">\n<Module "
        "type=\"solid\"/>\n");
    // No linear solver is named: FEBio's own default is Pardiso where it was built with it, else Skyline.
    // Each failed step is halved, up to 10 times.
    // No limit for the energy (etol): FEBio's product of force and movement cannot get below rounding when a
    // load is small. The limits for force and movement stay. min_residual is a squared force.
    // beta matters here only for the stiffness of a viscous part, which is wrong by gamma / beta = 2 without
    // it.
    const double step = model.seconds / model.steps;
    const double smallest_N = rounding_N(model);
    const bool saves = !model.save_at_s.empty();  // FEBio can go on only from a run that has a plot file
    text.add(
        "<Control><analysis>STATIC</analysis><time_steps>{}</time_steps><step_size>{}</step_size>\n"
        "<plot_level>{}</plot_level><output_level>{}</output_level>\n"
        "<time_stepper type=\"default\"><max_retries>10</max_retries><opt_iter>12</opt_iter><dtmin>{}</dtmin>"
        "<dtmax>{}</dtmax><aggressiveness>1</aggressiveness><cutback>0.5</cutback></time_stepper>\n"
        "<solver type=\"solid\"><symmetric_stiffness>symmetric</symmetric_stiffness><dtol>{}</dtol>"
        "<etol>0</etol><rtol>{}</rtol><min_residual>{}</min_residual><max_refs>25</max_refs><beta>0.5</beta>"
        "<qn_method type=\"BFGS\"><max_ups>0</max_ups></qn_method></solver></Control>\n",
        model.steps, step, saves ? "PLOT_FINAL" : "PLOT_NEVER",
        every_step ? "OUTPUT_MAJOR_ITRS"
        : saves    ? "OUTPUT_MUST_POINTS"
                   : "OUTPUT_FINAL",
        step / 2048.0, step, model.tolerance, model.tolerance, smallest_N * smallest_N);
    add_material(text, model.material);
    add_mesh(text, model);
    add_mesh_data(text, model);

    // A hold is a prescribed movement too, because FEBio reports no reaction for a "zero displacement".
    text.add("<Boundary>\n");
    for (std::size_t i = 0; i < model.moves.size(); ++i) {
        for (const char axis : axes) {
            text.add(
                "<bc type=\"prescribed displacement\" node_set=\"move{0}\"><dof>{1}</dof>"
                "<value lc=\"1\" type=\"map\">move{0}{1}</value></bc>\n",
                i, axis);
        }
    }
    text.add("</Boundary>\n");
    if (!model.loads.empty()) {
        text.add("<Loads>\n");
        for (std::size_t i = 0; i < model.loads.size(); ++i) {
            const Point each =
                (1.0 / static_cast<double>(model.loads[i].points.size())) * model.loads[i].force_N;
            text.add(
                "<nodal_load type=\"nodal_force\" node_set=\"load{}\"><value "
                "lc=\"1\">{},{},{}</value></nodal_load>\n",
                i, each[0], each[1], each[2]);
        }
        text.add("</Loads>\n");
    }
    text.add("<LoadData>\n");
    add_curve(text, 1, model.movement_curve, model.seconds);
    add_curve(text, 2, model.activation_curve, model.seconds);
    text.add(
        "</LoadData>\n<Output><logfile><node_data data=\"ux;uy;uz;Rx;Ry;Rz\" delim=\",\" "
        "file=\"points.txt\"/>"
        "<element_data data=\"sx;sy;sz;sxy;syz;sxz;J;V\" delim=\",\" "
        "file=\"elements.txt\"/></logfile></Output>\n"
        "</febio_spec>\n");
    const auto finished = [&](std::string feb) -> Outcome<std::string> {
        return saves ? add_save_times(std::move(feb), model.save_at_s, step) : std::move(feb);
    };
    if (model.raw.empty() && model.settings.empty()) return finished(text.take());
    const auto catalogue = adapters::catalogue_of(*make_adapter());
    if (!catalogue) return catalogue.problem();
    const auto with_settings = add_settings(text.take(), model.settings, *catalogue.value());
    if (!with_settings) return with_settings;
    // The study comes last, because it wins over the project.
    const auto whole = add_raw(with_settings.value(), model.raw, *catalogue.value());
    return whole ? finished(whole.value()) : whole;
}

}  // namespace matrix::febio
