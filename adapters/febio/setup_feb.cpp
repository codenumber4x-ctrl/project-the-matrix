// model.feb of a study with a list of parts. The mesh is written here. Everything else becomes the sections
// of raw.hpp, so FEBio's own list checks each name.
#include <algorithm>
#include <format>
#include <iterator>
#include <map>
#include <set>

#include "adapters/febio/febio.hpp"
#include "adapters/febio/raw.hpp"
#include "adapters/febio/setup.hpp"
#include "core/commands/closest.hpp"
#include "core/geometry/selection/region.hpp"
#include "core/project/parameters.hpp"

namespace matrix::febio {
namespace {

using adapters::Catalogue;
using geometry::JoinedParts;
using geometry::Place;
using geometry::RegionKind;
using validation::Setup;
using validation::SetupCondition;

/// Where a feature stands in a .feb file, by the class that FEBio gives as its base.
struct Slot {
    const char* section;
    const char* tag;
    const char* place;  ///< the word that names its region
};
const std::map<std::string, Slot> kSlots{{"FENodalBC", {"Boundary", "bc", "node_set"}},
                                         {"FESurfaceBC", {"Boundary", "bc", "surface"}},
                                         {"FEBoundaryCondition", {"Boundary", "bc", ""}},
                                         {"FERigidBC", {"Rigid", "rigid_bc", "rb"}},
                                         {"FERigidIC", {"Rigid", "rigid_ic", "rb"}},
                                         {"FERigidLoad", {"Rigid", "rigid_load", "rb"}},
                                         {"FERigidConnector", {"Rigid", "rigid_connector", ""}},
                                         {"FENodalLoad", {"Loads", "nodal_load", "node_set"}},
                                         {"FESurfaceLoad", {"Loads", "surface_load", "surface"}},
                                         {"FEBodyLoad", {"Loads", "body_load", "elem_set"}},
                                         {"FEInitialCondition", {"Initial", "ic", "node_set"}},
                                         {"FESurfacePairConstraint", {"Contact", "contact", "surface_pair"}},
                                         {"FENLConstraint", {"Constraints", "constraint", ""}},
                                         {"FESurfaceConstraint", {"Constraints", "constraint", "surface"}}};
/// Sections that a step may have. Others belong to the whole file.
const std::set<std::string> kOfStep{"Control", "Initial",     "Boundary", "Loads",
                                    "Contact", "Constraints", "Rigid",    "MeshAdaptor"};

Problem wrong(std::string text, std::string fix) { return {"E-INPUT", std::move(text), std::move(fix)}; }

/// Adds what the study says in FEBio's words. Lists grow, tables are joined, and values are replaced.
void join(Json& into, const Json& more) {
    if (!into.is_object() || !more.is_object()) {
        into = more;
        return;
    }
    for (const auto& [name, value] : more.items()) {
        if (into.contains(name) && into[name].is_array() && !into[name].empty() &&
            into[name][0].is_object()) {
            if (value.is_array()) {
                into[name].insert(into[name].end(), value.begin(), value.end());
            } else {
                into[name].push_back(value);
            }
        } else if (into.contains(name)) {
            join(into[name], value);
        } else {
            into[name] = value;
        }
    }
}

/// Load curves get numbers from 1 without gaps, as FEBio wants, and each is written once.
class Curves {
  public:
    explicit Curves(const Setup& setup) : setup_(setup) {}

    int even(std::size_t step) {
        const double start = setup_.start_s(step);
        return add(Json::array({Json{start, 0.0}, Json{start + setup_.steps.at(step).end_time_s, 1.0}}),
                   "LINEAR");
    }
    Outcome<int> named(const std::string& name) {
        const auto found = std::ranges::find(setup_.curves, name, &validation::SetupCurve::name);
        if (found == setup_.curves.end()) {
            return Problem{"E-NOTFOUND", std::format("There is no curve \"{}\"", name),
                           "Add it under curves"};
        }
        const auto* shape = found->shape == "steps"    ? "STEP"
                            : found->shape == "smooth" ? "SMOOTH STEP"
                                                       : "LINEAR";
        return add(Json(found->points), shape);
    }
    /// FEBio stops exactly at the times of the curve that belongs to its longest step.
    int stops(double step_s, const std::vector<double>& times) {
        Json points = Json::array({Json{0.0, step_s}});
        for (const double time : times) {
            if (time > 0.0) points.push_back(Json{time, step_s});
        }
        return add(std::move(points), "LINEAR");
    }
    [[nodiscard]] const Json& all() const { return all_; }

  private:
    int add(Json points, const char* shape) {
        Json curve{{"type", "loadcurve"},
                   {"interpolate", shape},
                   {"extend", "CONSTANT"},
                   {"points", {{"pt", std::move(points)}}}};
        for (std::size_t i = 0; i < all_.size(); ++i) {
            Json same = all_[i];
            same.erase("id");
            if (same == curve) return static_cast<int>(i) + 1;
        }
        curve["id"] = all_.size() + 1;
        all_.push_back(std::move(curve));
        return static_cast<int>(all_.size());
    }

    const Setup& setup_;
    Json all_ = Json::array();
};

/// Turns a table in FEBio's words into SI: "5 kPa" becomes 5000, and over_time becomes the number of a curve.
class Values {
  public:
    Values(const Catalogue& catalogue, Curves& curves) : catalogue_(catalogue), curves_(curves) {}

    Outcome<Json> of(const Json& feature, const Json& given) {
        Json made = Json::object();
        for (const auto& [name, value] : given.items()) {
            const auto part =
                std::ranges::find_if(feature["parts"], [&](const Json& one) { return one["name"] == name; });
            auto one = part != feature["parts"].end() ? parts(*part, value) : setting(feature, name, value);
            if (!one) return one.problem();
            made[name] = std::move(one.value());
        }
        return made;
    }

  private:
    Outcome<Json> parts(const Json& part, const Json& value) {
        if (value.is_array() && !value.empty() && value[0].is_object()) {
            Json list = Json::array();
            for (const auto& one : value) {
                auto made = parts(part, one);
                if (!made) return made;
                list.push_back(std::move(made.value()));
            }
            return list;
        }
        if (!value.is_object() || !value.contains("type")) return value;
        for (const auto& feature : catalogue_.features) {
            if (feature["name"] == value["type"] && feature["base"] == part["holds"])
                return of(feature, value);
        }
        for (const auto& feature : catalogue_.features) {
            if (feature["name"] == value["type"]) return of(feature, value);
        }
        return value;  // raw.hpp says that FEBio does not know it
    }

    Outcome<Json> setting(const Json& feature, const std::string& name, const Json& value) {
        const auto about =
            std::ranges::find_if(feature["settings"], [&](const Json& one) { return one["name"] == name; });
        const std::string unit = about != feature["settings"].end() ? about->value("unit", "") : "";
        if (value.is_object()) {
            Json made = value;
            if (made.contains("over_time")) {
                const auto curve =
                    curves_.named(made["over_time"].is_string() ? made["over_time"] : Json(""));
                if (!curve) return curve.problem();
                made.erase("over_time");
                made["lc"] = curve.value();
            }
            if (made.contains("value")) {
                auto number = in_si(feature, name, made["value"], unit);
                if (!number) return number;
                made["value"] = std::move(number.value());
            }
            return made;
        }
        return in_si(feature, name, value, unit);
    }

    static Outcome<Json> in_si(const Json& feature, const std::string& name, const Json& value,
                               const std::string& unit) {
        if (value.is_array()) {
            Json list = Json::array();
            for (const auto& one : value) {
                auto made = in_si(feature, name, one, unit);
                if (!made) return made;
                list.push_back(std::move(made.value()));
            }
            return list;
        }
        if (!value.is_string()) return value;
        const auto& text = value.get_ref<const std::string&>();
        if (text.empty() || std::string_view("0123456789+-.").find(text.front()) == std::string_view::npos) {
            return value;
        }
        const auto read = project::evaluate(text, Json::object());
        if (!read) return value;  // a formula in the words of FEBio
        const auto wanted = units::parse_unit(unit);
        const auto& has = read.value().unit.dimension;
        if (!unit.empty() && wanted && wanted.value().dimension != has) {
            return Problem{"E-UNIT",
                           std::format("{} of {} is a value in {}, so it cannot be \"{}\"", name,
                                       feature["name"].get<std::string>(), unit, text),
                           std::format("Write it like 1 {}", unit)};
        }
        return Json(read.value().si);
    }

    const Catalogue& catalogue_;
    Curves& curves_;
};

/// Names stand in the file as text and in lists, so commas and marks are left out.
std::string safe(const std::string& name) {
    std::string made = name;
    std::ranges::replace_if(
        made,
        [](char c) { return std::string_view(",<>&\"'@:").find(c) != std::string_view::npos || c == '\n'; },
        '_');
    return made;
}

class Writer {
  public:
    Writer(const adapters::SolverStep& step, const Catalogue& catalogue)
        : step_(step),
          setup_(*step.study.setup),
          parts_(*step.parts),
          catalogue_(catalogue),
          curves_(setup_),
          values_(catalogue, curves_) {}

    Outcome<std::string> write() {
        const auto module = module_for(setup_.steps.front().physics, catalogue_);
        if (!module) return module.problem();
        module_ = module.value();
        for (const auto step : {&Writer::materials, &Writer::steps, &Writer::outputs}) {
            if (auto problem = (this->*step)()) return *problem;
        }
        raw_["LoadData"]["load_controller"] = curves_.all();
        const auto feb = add_raw(mesh(), raw_, catalogue_);
        if (!feb) return feb;
        return add_settings(feb.value(), step_.settings, catalogue_);
    }

  private:
    using Step = std::optional<Problem>;

    [[nodiscard]] const Json* feature(const std::string& kind, const std::string& name) const {
        const auto found = std::ranges::find_if(
            catalogue_.features, [&](const Json& one) { return one["name"] == name && one["kind"] == kind; });
        return found == catalogue_.features.end() ? nullptr : &*found;
    }

    /// The part that this place is, or is on, if it is a rigid one.
    [[nodiscard]] const validation::SetupPart* rigid_part(const std::string& where) const {
        const auto region = std::ranges::find(setup_.regions, where, &validation::SetupRegion::name);
        for (const auto& part : setup_.parts) {
            const bool here = region != setup_.regions.end() ? region->part == part.item : part.name == where;
            if (here && part.rigid) return &part;
        }
        return nullptr;
    }

    Step materials() {
        Json list = Json::array();
        const auto add = [&](Json material, const std::string& name) {
            material["id"] = list.size() + 1;
            material["name"] = name;
            list.push_back(std::move(material));
        };
        for (const auto& part : setup_.parts) {
            if (part.rigid) {
                const auto own =
                    std::ranges::find(setup_.materials, part.material, &validation::SetupMaterial::name);
                const double density = own != setup_.materials.end() && own->values.contains("density")
                                           ? own->values.at("density")
                                           : 1.0;
                add({{"type", "rigid body"}, {"density", density}}, safe(part.name));
                material_of_[part.name] = safe(part.name);
                continue;
            }
            const std::string name = "material " + safe(part.material);
            material_of_[part.name] = name;
            if (!made_.insert(name).second) continue;
            auto material =
                solid(*std::ranges::find(setup_.materials, part.material, &validation::SetupMaterial::name));
            if (!material) return material.problem();
            add(std::move(material.value()), name);
        }
        raw_["Material"]["material"] = std::move(list);
        return std::nullopt;
    }

    Outcome<Json> solid(const validation::SetupMaterial& material) {
        const auto& ours = material.values;
        const auto own = material.tools.find(step_.study.solver);
        if (own == material.tools.end()) {
            if (!ours.contains("youngs_modulus") || !ours.contains("poisson_ratio")) {
                return wrong(std::format("The material \"{}\" has no youngs_modulus or no poisson_ratio",
                                         material.name),
                             "Add them, or a section of the solver with a material of its own");
            }
            return Json{{"type", "neo-Hookean"},
                        {"density", ours.contains("density") ? ours.at("density") : 0.0},
                        {"E", ours.at("youngs_modulus")},
                        {"v", ours.at("poisson_ratio")}};
        }
        const std::string type = own->value("type", "");
        const auto* about = feature("material", type);
        if (about == nullptr) {
            return Problem{"E-NOTFOUND", std::format("FEBio has no material \"{}\"", type),
                           "Search with: matrix tool search " + type};
        }
        auto made = values_.of(*about, *own);
        if (!made) return made;
        const bool wants_density = std::ranges::any_of(
            (*about)["settings"], [](const Json& one) { return one["name"] == "density"; });
        if (wants_density && !made.value().contains("density") && ours.contains("density")) {
            made.value()["density"] = ours.at("density");
        }
        return made;
    }

    Step steps() {
        Json list = Json::array();
        for (std::size_t i = 0; i < setup_.steps.size(); ++i) {
            const auto& one = setup_.steps[i];
            Json step{{"id", i + 1}, {"name", safe(one.id)}, {"Control", control(i)}};
            for (const auto* conditions : {&setup_.conditions, &one.conditions}) {
                // What acts in every step stands outside of the steps.
                const bool always = conditions == &setup_.conditions;
                if (always && i > 0) continue;
                for (const auto& condition : *conditions) {
                    if (auto problem = add_condition(condition, i, always ? raw_ : step)) return problem;
                }
            }
            if (const auto own = one.tools.find(step_.study.solver); own != one.tools.end()) {
                for (const auto& [section, value] : own->items()) {
                    join((kOfStep.contains(section) ? step : raw_)[section], value);
                }
            }
            list.push_back(std::move(step));
        }
        raw_["Step"]["step"] = std::move(list);
        return std::nullopt;
    }

    [[nodiscard]] Json control(std::size_t number) {
        const auto& one = setup_.steps[number];
        const double step_s = one.end_time_s / one.steps;
        const auto times = setup_.wanted_times();
        Json longest = step_s;
        if (!times.empty()) longest = Json{{"lc", curves_.stops(step_s, times)}, {"value", 1}};
        Json control{{"analysis", analysis(one.dynamic)},
                     {"time_steps", one.steps},
                     {"step_size", step_s},
                     {"plot_level", times.empty() ? "PLOT_MAJOR_ITRS" : "PLOT_MUST_POINTS"},
                     {"output_level", "OUTPUT_MAJOR_ITRS"},
                     {"time_stepper",
                      {{"type", "default"},
                       {"max_retries", 10},
                       {"opt_iter", 12},
                       {"dtmin", step_s / 2048.0},
                       {"dtmax", longest},
                       {"aggressiveness", 1},
                       {"cutback", 0.5}}},
                     {"solver", {{"type", module_}}}};
        if (times.empty()) control["plot_stride"] = setup_.outputs.every_steps;
        // As for a study with one part, see write_feb.cpp. Other physics keep the limits of FEBio.
        const double smallest_N = std::max(1e-10, rounding_of(step_));
        if (module_ == "solid") {
            control["solver"].update(
                {{"symmetric_stiffness", anything_slides() ? "non-symmetric" : "symmetric"},
                 {"dtol", pairs_exist() ? 1e-6 : 1e-9},
                 {"etol", 0},
                 {"rtol", 1e-9},
                 {"max_refs", 25},
                 {"min_residual", smallest_N * smallest_N},
                 {"qn_method", {{"type", "BFGS"}, {"max_ups", 0}}}});
        }
        return control;
    }

    template <class Test>
    [[nodiscard]] bool any_condition(Test test) const {
        return std::ranges::any_of(setup_.conditions, test) ||
               std::ranges::any_of(
                   setup_.steps, [&](const auto& one) { return std::ranges::any_of(one.conditions, test); });
    }
    /// The stiffness of a sliding contact is not symmetric, also without friction.
    [[nodiscard]] bool anything_slides() const {
        return any_condition(
            [](const SetupCondition& one) { return one.kind == "contact" && one.how != "tied"; });
    }
    /// Contacts jump between open and closed, and settle less exactly.
    [[nodiscard]] bool pairs_exist() const {
        return any_condition(
            [](const SetupCondition& one) { return one.kind == "contact" || one.where.size() == 2; });
    }

    [[nodiscard]] std::string analysis(bool dynamic) const {
        const auto* about = feature("analysis", module_);
        if (about == nullptr) return dynamic ? "DYNAMIC" : "STATIC";
        for (const auto& one : (*about)["settings"]) {
            if (one["name"] == "analysis") return one["choices"][dynamic ? 1 : 0];
        }
        return "STATIC";
    }

    static void put(Json& into, const Slot& slot, Json made) {
        auto& list = into[slot.section][slot.tag];
        if (list.is_null()) list = Json::array();
        list.push_back(std::move(made));
    }

    /// {lc, value}, so that the value follows its curve.
    Outcome<int> curve_of(const SetupCondition& condition, std::size_t step) {
        if (condition.over_time.empty()) return curves_.even(step);
        return curves_.named(condition.over_time);
    }

    Step add_condition(const SetupCondition& condition, std::size_t step, Json& into) {
        const auto& kind = condition.kind;
        const auto own = condition.tools.value(step_.study.solver, Json::object());
        if (kind == "feature") return add_feature(condition, own, into);
        const auto curve = curve_of(condition, step);
        if (!curve) return curve.problem();
        const auto name = safe(condition.name);
        const auto change = [&](Json made) {
            join(made, own);
            return made;
        };
        const auto scaled = [&](double value) { return Json{{"lc", curve.value()}, {"value", value}}; };
        if (kind == "contact") return add_contact(condition, change, into);
        if (kind == "spring") {
            return add_springs(condition, change({{"type", "linear spring"}, {"E", condition.value.front()}}),
                               true);
        }
        for (const auto& where : condition.where) {
            const auto* rigid = rigid_part(where);
            const auto& place = parts_.places.at(where);
            if (kind == "gravity") {
                if (place.tets.empty())
                    return wrong(std::format("\"{}\" has no volume to pull at", where), "Name the part");
                use(where, "elem_set");
                Json pull = Json::array();  // FEBio counts it the other way round
                for (const double one : condition.value) pull.push_back(-one);
                put(into, kSlots.at("FEBodyLoad"),
                    change({{"name", name},
                            {"type", "body force"},
                            {"elem_set", safe(where)},
                            {"force", {{"lc", curve.value()}, {"value", pull}}}}));
            } else if (rigid != nullptr && kind != "pressure") {
                add_rigid(condition, safe(rigid->name), scaled, change, into);
            } else if (kind == "hold" || kind == "move") {
                use(where, "node_set");
                for (std::size_t axis = 0; axis < 3; ++axis) {
                    const char letter = "xyz"[axis];
                    if (kind == "hold" && condition.axes.find(letter) == std::string::npos) continue;
                    // Not "zero displacement": FEBio then does not tell the force that holds the part.
                    put(into, kSlots.at("FENodalBC"),
                        change({{"name", std::format("{} {}", name, letter)},
                                {"type", "prescribed displacement"},
                                {"node_set", safe(where)},
                                {"dof", std::string(1, letter)},
                                {"value", scaled(kind == "hold" ? 0.0 : condition.value[axis])},
                                {"relative", 0}}));
                }
            } else if (kind == "load") {
                use(where, "node_set");
                Json each = Json::array();
                for (const double force : condition.value) {
                    each.push_back(force / static_cast<double>(place.points.size()));
                }
                put(into, kSlots.at("FENodalLoad"),
                    change({{"name", name},
                            {"type", "nodal_force"},
                            {"node_set", safe(where)},
                            {"value", {{"lc", curve.value()}, {"value", each}}}}));
            } else if (kind == "pressure") {
                if (auto problem = needs_faces(where)) return problem;
                put(into, kSlots.at("FESurfaceLoad"),
                    change({{"name", name},
                            {"type", "pressure"},
                            {"surface", safe(where)},
                            {"pressure", scaled(condition.value.front())}}));
            } else {
                return wrong(std::format("FEBio has no simple condition \"{}\"", kind),
                             "Use a feature of FEBio for it");
            }
        }
        return std::nullopt;
    }

    /// Any place on a rigid part stands for the whole part.
    template <class Scaled, class Change>
    void add_rigid(const SetupCondition& condition, const std::string& part, Scaled scaled, Change change,
                   Json& into) {
        const auto name = safe(condition.name);
        if (condition.kind == "hold") {
            Json made{{"name", name}, {"type", "rigid_fixed"}, {"rb", part}};
            for (const char letter : condition.axes) made[std::format("R{}_dof", letter)] = 1;
            if (condition.axes == "xyz") made.update({{"Ru_dof", 1}, {"Rv_dof", 1}, {"Rw_dof", 1}});
            return put(into, kSlots.at("FERigidBC"), change(std::move(made)));
        }
        const bool moves = condition.kind == "move";
        for (std::size_t axis = 0; axis < 3; ++axis) {
            const char letter = "xyz"[axis];
            if (!moves && condition.value[axis] == 0.0) continue;
            put(into, kSlots.at(moves ? "FERigidBC" : "FERigidLoad"),
                change({{"name", std::format("{} {}", name, letter)},
                        {"type", moves ? "rigid_displacement" : "rigid_force"},
                        {"rb", part},
                        {"dof", moves ? std::string(1, letter) : std::format("R{}", letter)},
                        {"value", scaled(condition.value[axis])}}));
        }
    }

    template <class Change>
    Step add_contact(const SetupCondition& condition, Change change, Json& into) {
        const auto name = safe(condition.name);
        for (const auto& where : condition.where) {
            if (auto problem = needs_faces(where)) return problem;
        }
        pairs_[name] = {safe(condition.where[0]), safe(condition.where[1])};
        const bool tied = condition.how == "tied";
        Json made{{"name", name},
                  {"type", tied ? "tied-elastic" : "sliding-elastic"},
                  {"surface_pair", name},
                  {"auto_penalty", 1},
                  {"symmetric_stiffness", tied ? 1 : 0}};
        if (!tied) {
            made["fric_coeff"] = condition.friction;
            // Which face each point touches is looked for in the first 6 rounds of a step only. Else a point
            // at an edge can jump between two faces for ever, and no smaller step helps.
            made["seg_up"] = 6;
        }
        made = change(std::move(made));
        rename_type(made);
        put(into, kSlots.at("FESurfacePairConstraint"), std::move(made));
        return std::nullopt;
    }

    /// From each point of the first region to the nearest one of the second. `shared`: together they are as
    /// stiff as one.
    Step add_springs(const SetupCondition& condition, Json material, bool shared) {
        if (condition.where.size() != 2) {
            return wrong(std::format("The springs \"{}\" need two regions", condition.name),
                         "Name them under where");
        }
        const auto& from = parts_.places.at(condition.where[0]).points;
        const auto& to = parts_.places.at(condition.where[1]).points;
        const auto at = [&](std::int32_t point) {
            return parts_.mesh.points[static_cast<std::size_t>(point)];
        };
        auto& pairs = springs_[safe(condition.name)];
        for (const auto point : from) {
            const auto nearest = std::ranges::min(
                to, {}, [&](std::int32_t other) { return geometry::length(at(other) - at(point)); });
            if (nearest != point) pairs.emplace_back(point, nearest);
        }
        if (pairs.empty())
            return wrong(std::format("The springs \"{}\" join a region to itself", condition.name),
                         "Choose two places");
        if (shared) material["E"] = material["E"].get<double>() / static_cast<double>(pairs.size());
        auto& section = raw_["Discrete"];
        if (section.is_null()) section = {{"discrete_material", Json::array()}, {"discrete", Json::array()}};
        const auto id = section["discrete"].size() + 1;
        material["id"] = id;
        material["name"] = safe(condition.name);
        section["discrete_material"].push_back(std::move(material));
        section["discrete"].push_back({{"dmat", id}, {"discrete_set", safe(condition.name)}});
        return std::nullopt;
    }

    /// `feature` in a section of FEBio chooses another one than ours.
    static void rename_type(Json& made) {
        if (!made.contains("feature")) return;
        const auto name = made["feature"].get<std::string>();
        made["type"] = name.substr(name.find('/') + 1);
        made.erase("feature");
    }

    Step add_feature(const SetupCondition& condition, const Json& own, Json& into) {
        const auto name = own.value("feature", "");
        const auto about = adapters::find_feature(catalogue_, name);
        if (!about) return about.problem();
        if (about.value()["kind"] == "discrete material") {
            Json settings = own;
            settings.erase("feature");
            auto made = values_.of(about.value(), settings);
            if (!made) return made.problem();
            made.value()["type"] = about.value()["name"];
            return add_springs(condition, std::move(made.value()), false);
        }
        const auto slot = kSlots.find(about.value()["base"].get<std::string>());
        if (slot == kSlots.end()) {
            return wrong(
                std::format("{} is a {}, not a condition", name, about.value()["kind"].get<std::string>()),
                "Use it as a material, or in the febio section of a step");
        }
        Json settings = own;
        settings.erase("feature");
        auto made = values_.of(about.value(), settings);
        if (!made) return made.problem();
        made.value().update({{"name", safe(condition.name)}, {"type", about.value()["name"]}});
        const std::string word = slot->second.place;
        const auto places = condition.where.size();
        const std::size_t needed = word == "surface_pair" ? 2 : word.empty() || word == "elem_set" ? 0 : 1;
        if (places < needed) {
            return wrong(std::format("The condition \"{}\" needs {}", condition.name,
                                     needed == 2 ? "two regions" : "a region"),
                         "Name it under where");
        }
        if (word == "surface_pair") {
            for (const auto& where : condition.where) {
                if (auto problem = needs_faces(where)) return problem;
            }
            pairs_[safe(condition.name)] = {safe(condition.where[0]), safe(condition.where[1])};
            made.value()["surface_pair"] = safe(condition.name);
            put(into, slot->second, std::move(made.value()));
        } else if (places == 0 || word.empty()) {
            put(into, slot->second, std::move(made.value()));
        } else {
            for (const auto& where : condition.where) {
                Json one = made.value();
                if (word == "rb") {
                    const auto* rigid = rigid_part(where);
                    if (rigid == nullptr)
                        return wrong(std::format("\"{}\" is not a rigid part", where),
                                     "Write rigid: true for the part");
                    one["rb"] = safe(rigid->name);
                } else {
                    if (word == "surface") {
                        if (auto problem = needs_faces(where)) return problem;
                    }
                    use(where, word);
                    one[word] = safe(where);
                }
                put(into, slot->second, std::move(one));
            }
        }
        return std::nullopt;
    }

    Step needs_faces(const std::string& where) {
        if (parts_.places.at(where).faces.empty()) {
            return wrong(std::format("The region \"{}\" has no faces", where), "Name faces for it");
        }
        use(where, "surface");
        return std::nullopt;
    }
    void use(const std::string& where, const std::string& as) { used_.insert({where, as}); }

    Step outputs() {
        const auto names = plot_variables(setup_, catalogue_);
        if (!names) return names.problem();
        Json list = Json::array();
        for (const auto& name : names.value()) list.push_back({{"type", name}});
        raw_["Output"]["plotfile"] = {{"type", "febio"}, {"var", list}, {"compression", 0}};
        return std::nullopt;
    }

    template <class... More>
    void add(std::format_string<More...> format, More&&... more) {
        std::format_to(std::back_inserter(text_), format, std::forward<More>(more)...);
    }
    template <class List>
    void add_numbers(const List& list) {
        bool first = true;
        for (const auto one : list) {
            add("{}{}", first ? "" : ",", one + 1);
            first = false;
        }
    }

    /// The skeleton: only the regions that something uses are written.
    std::string mesh() {
        add("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<febio_spec version=\"4.0\">\n<Module "
            "type=\"{}\"/>\n",
            module_);
        add("<Mesh>\n<Nodes name=\"points\">\n");
        const auto& mesh = parts_.mesh;
        for (std::size_t i = 0; i < mesh.points.size(); ++i) {
            const auto& p = mesh.points[i];
            add("<node id=\"{}\">{},{},{}</node>\n", i + 1, p[0], p[1], p[2]);
        }
        add("</Nodes>\n");
        for (const auto& part : parts_.parts) {
            add("<Elements type=\"tet4\" name=\"{}\">\n", safe(part.name));
            for (std::size_t i = part.first_tet; i < part.first_tet + part.tets; ++i) {
                add("<elem id=\"{}\">", i + 1);
                add_numbers(mesh.tets[i]);
                add("</elem>\n");
            }
            add("</Elements>\n");
        }
        for (const auto& [name, as] : used_) {
            const auto& place = parts_.places.at(name);
            if (as == "node_set") {
                add("<NodeSet name=\"{}\">", safe(name));
                add_numbers(place.points);
                add("</NodeSet>\n");
            } else if (as == "surface") {
                add("<Surface name=\"{}\">\n", safe(name));
                for (std::size_t i = 0; i < place.faces.size(); ++i) {
                    add("<tri3 id=\"{}\">", i + 1);
                    add_numbers(place.faces[i]);
                    add("</tri3>\n");
                }
                add("</Surface>\n");
            } else if (std::ranges::find(parts_.parts, name, &JoinedParts::Part::name) ==
                       parts_.parts.end()) {
                add("<ElementSet name=\"{}\">", safe(name));  // each part is one already
                add_numbers(place.tets);
                add("</ElementSet>\n");
            }
        }
        for (const auto& [name, pairs] : springs_) {
            add("<DiscreteSet name=\"{}\">\n", name);
            for (const auto& [a, b] : pairs) add("<delem>{},{}</delem>\n", a + 1, b + 1);
            add("</DiscreteSet>\n");
        }
        for (const auto& [name, both] : pairs_) {
            add("<SurfacePair name=\"{}\"><primary>{}</primary><secondary>{}</secondary></SurfacePair>\n",
                name, both.first, both.second);
        }
        add("</Mesh>\n<MeshDomains>\n");
        for (const auto& part : parts_.parts) {
            add("<SolidDomain name=\"{}\" mat=\"{}\"/>\n", safe(part.name), material_of_.at(part.name));
        }
        add("</MeshDomains>\n</febio_spec>\n");
        return std::move(text_);
    }

    const adapters::SolverStep& step_;
    const Setup& setup_;
    const JoinedParts& parts_;
    const Catalogue& catalogue_;
    Curves curves_;
    Values values_;
    std::string module_;
    Json raw_ = Json::object();
    std::map<std::string, std::string> material_of_;
    std::set<std::string> made_;
    std::set<std::pair<std::string, std::string>> used_;
    std::map<std::string, std::pair<std::string, std::string>> pairs_;
    std::map<std::string, std::vector<std::pair<std::int32_t, std::int32_t>>> springs_;
    std::string text_;
};

}  // namespace

namespace {

/// A list where FEBio wants a word, and the like. raw.hpp does not say each of these by itself.
Problem not_understood(const Json::exception& error) {
    return wrong(std::format("A value in the words of FEBio has the wrong form: {}", error.what()),
                 "Compare it with: matrix tool describe NAME");
}

}  // namespace

Outcome<std::string> module_for(const std::string& physics, const Catalogue& catalogue) {
    const std::string wanted = physics == "structure" ? "solid" : physics;
    std::vector<std::string> known{"structure"};
    for (const auto& one : catalogue.features) {
        if (one["kind"] != "analysis") continue;
        known.push_back(one["name"]);
        if (one["name"] == wanted) return wanted;
    }
    return Problem{"E-INPUT",
                   std::format("FEBio has no physics \"{}\"{}", physics, did_you_mean(physics, known)),
                   "Use structure, or a module of FEBio"};
}

const std::vector<PlotName>& plot_names() {
    namespace names = adapters::field_names;
    static const std::vector<PlotName> all{
        {"movement", "displacement", names::kMovement},
        {"reaction", "reaction forces", names::kReaction},
        {"stress", "stress", names::kStress},
        {"volume ratio", "relative volume", names::kVolumeRatio},
        {"strain", "Lagrange strain", "strain"},
        {"contact pressure", "contact pressure", "contact pressure (Pa)"},
        {"speed", "nodal fluid velocity", "speed (m/s)"},
        {"pressure", "fluid pressure", "pressure (Pa)"},
        {"temperature", "fluid temperature", "temperature (K)"},
        {"concentration", "solute concentration", "concentration (mol/m^3)"}};
    return all;
}

Outcome<std::vector<std::string>> plot_variables(const Setup& setup, const Catalogue& catalogue) {
    std::vector<std::string> names;
    const auto add = [&](const std::string& name) {
        if (std::ranges::find(names, name) == names.end()) names.push_back(name);
    };
    const auto& physics = setup.steps.front().physics;
    // Our own checks and pictures need these wherever a solid moves.
    if (physics.find("fluid") == std::string::npos) {
        for (const char* name : {"displacement", "reaction forces", "stress", "relative volume"}) add(name);
    }
    std::vector<std::string> known;
    for (const auto& one : plot_names()) known.emplace_back(one.ours);
    for (const auto& wanted : setup.outputs.values) {
        const auto found =
            std::ranges::find_if(plot_names(), [&](const auto& one) { return wanted == one.ours; });
        if (found == plot_names().end()) {
            return Problem{"E-INPUT",
                           std::format("FEBio does not save \"{}\"{}", wanted, did_you_mean(wanted, known)),
                           "Put a name of FEBio's own list in a febio list beside values"};
        }
        add(found->febio);
    }
    const auto own = setup.outputs.tools.find(setup.steps.front().solver);
    if (own != setup.outputs.tools.end()) {
        std::vector<std::string> all;
        for (const auto& one : catalogue.features) {
            if (one["kind"] == "plot data") all.push_back(one["name"]);
        }
        for (const auto& one : *own) {
            const std::string name = one.is_string() ? one.get<std::string>() : one.dump();
            // name=parameter and name['part'] are FEBio's own ways to choose
            const auto start = name.substr(0, name.find_first_of("[=("));
            if (std::ranges::find(all, start) == all.end()) {
                return Problem{"E-NOTFOUND",
                               std::format("FEBio cannot save \"{}\"{}", name, did_you_mean(start, all)),
                               "Search with: matrix tool search --kind \"plot data\""};
            }
            add(name);
        }
    }
    return names;
}

double rounding_of(const adapters::SolverStep& step) {
    Model model;
    model.mesh = step.mesh;
    for (const auto& material : step.study.setup->materials) {
        const auto stiffness = material.values.find("youngs_modulus");
        if (stiffness == material.values.end() || stiffness->second <= model.material.youngs_modulus_Pa)
            continue;
        model.material.youngs_modulus_Pa = stiffness->second;
        const auto ratio = material.values.find("poisson_ratio");
        model.material.poisson_ratio = ratio == material.values.end() ? 0.0 : ratio->second;
    }
    return rounding_N(model);
}

Outcome<std::string> write_setup(const adapters::SolverStep& step, const Catalogue& catalogue) {
    try {
        return Writer(step, catalogue).write();
    } catch (const Json::exception& error) {
        return not_understood(error);
    }
}

std::vector<validation::Mistake> check_setup(const Setup& setup, const Catalogue& catalogue) try {
    std::vector<validation::Mistake> found;
    const auto note = [&](const Problem& problem, std::string field) {
        found.push_back({problem, 0, std::move(field), true});
    };
    Curves curves(setup);
    Values values(catalogue, curves);
    const std::string tool = setup.steps.front().solver;
    if (const auto module = module_for(setup.steps.front().physics, catalogue); !module) {
        note(module.problem(), "steps[1].physics");
    }
    for (const auto& material : setup.materials) {
        const auto own = material.tools.find(tool);
        if (own == material.tools.end()) continue;
        const auto about = adapters::find_feature(catalogue, "material/" + own->value("type", ""));
        const auto made = about ? values.of(about.value(), *own) : Outcome<Json>(about.problem());
        if (!made) note(made.problem(), "materials." + material.name);
    }
    const auto check = [&](const std::vector<SetupCondition>& list, const std::string& field) {
        for (std::size_t i = 0; i < list.size(); ++i) {
            const auto own = list[i].tools.find(tool);
            if (list[i].kind != "feature" || own == list[i].tools.end()) continue;
            const auto about = adapters::find_feature(catalogue, own->value("feature", ""));
            Json settings = *own;
            settings.erase("feature");
            auto made = about ? values.of(about.value(), settings) : Outcome<Json>(about.problem());
            if (made) {
                for (const auto& part : about.value()["parts"])
                    settings.erase(part["name"].get<std::string>());
            }
            const auto bad =
                made ? adapters::check_values(about.value(), settings) : std::optional<Problem>();
            const auto place = std::format("{}[{}]", field, i + 1);
            if (!made) note(made.problem(), place);
            if (bad) note(*bad, place);
        }
    };
    check(setup.conditions, "conditions");
    for (std::size_t i = 0; i < setup.steps.size(); ++i) {
        check(setup.steps[i].conditions, std::format("steps[{}].conditions", i + 1));
    }
    if (const auto names = plot_variables(setup, catalogue); !names) note(names.problem(), "outputs");
    return found;
} catch (const Json::exception& error) {
    return {{not_understood(error), 0, "", true}};
}

}  // namespace matrix::febio
