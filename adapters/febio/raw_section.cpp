#include "adapters/febio/raw_section.hpp"

#include <algorithm>
#include <format>
#include <optional>

#include "core/commands/closest.hpp"

namespace matrix::febio {

std::string word(const Json& value) {
    if (value.is_string()) return value.get<std::string>();
    if (value.is_boolean()) return value.get<bool>() ? "1" : "0";
    if (value.is_null()) return "";
    if (value.is_number_float()) return std::format("{}", value.get<double>());
    if (!value.is_array()) return value.dump();
    std::string all;
    for (const auto& one : value) all += (all.empty() ? "" : ",") + word(one);
    return all;
}

namespace {

using adapters::Catalogue;
using Names = std::vector<std::string>;

/// In the order in which FEBio wants to read them
const Names kSections{"Module",      "Globals",  "Control", "Material", "Mesh",    "MeshDomains", "MeshData",
                      "Boundary",    "Loads",    "Initial", "Rigid",    "Contact", "Constraints", "Discrete",
                      "MeshAdaptor", "LoadData", "Step",    "Scripts",  "Output"};
/// Sections without features, which FEBio checks by itself
const Names kFree{"Module", "Globals", "Mesh", "MeshDomains", "MeshData", "Discrete", "Scripts"};
const Names kAttributes{"type",      "id",           "name",     "lc",    "mat",         "node_set",
                        "surface",   "surface_pair", "elem_set", "edge",  "lid",         "elem_type",
                        "data_type", "data",         "file",     "delim", "format",      "datatype",
                        "generator", "nodes",        "elements", "dmat",  "discrete_set"};

/// Which kind of feature an element holds. Several features have the same name in different kinds.
const std::map<std::string, std::string> kKinds{{"material", "material"},
                                                {"bc", "boundary condition"},
                                                {"rigid_bc", "boundary condition"},
                                                {"ic", "initial condition"},
                                                {"rigid_ic", "initial condition"},
                                                {"nodal_load", "load"},
                                                {"surface_load", "load"},
                                                {"edge_load", "load"},
                                                {"body_load", "load"},
                                                {"rigid_load", "load"},
                                                {"contact", "contact"},
                                                {"constraint", "constraint"},
                                                {"rigid_connector", "constraint"},
                                                {"load_controller", "load controller"},
                                                {"mesh_adaptor", "mesh adaptor"},
                                                {"criterion", "mesh adaptor criterion"},
                                                {"solver", "solver"},
                                                {"time_stepper", "time stepper"},
                                                {"var", "plot data"},
                                                {"linear_solver", "linear solver"},
                                                {"qn_method", "newton strategy"}};

bool holds(const Names& names, const std::string& name) {
    return std::ranges::find(names, name) != names.end();
}

bool is_one_value(const Json& value) {
    return !value.is_structured() ||
           (value.is_array() && std::ranges::all_of(value, [](const Json& one) { return one.is_number(); }));
}

/// Turns the plain data into elements, and checks each name on the way. The first mistake ends it.
class Builder {
  public:
    explicit Builder(const Catalogue& catalogue) : catalogue_(catalogue) {}

    [[nodiscard]] const std::optional<Problem>& problem() const { return problem_; }

    Element section(const std::string& name, const Json& value, const std::string& module) {
        Element made{.tag = name, .attributes = {}, .text = {}, .children = {}};
        if (!value.is_object()) {
            fail("E-INPUT", std::format("{} has no fields", name),
                 "Give the elements of this section by name");
        } else if (name == "Control") {
            fill(made, value, features("analysis", module));
        } else if (name == "Step") {
            for (const auto& [tag, steps] : value.items())
                each(steps, [&](const Json& one) { step(made, tag, one, module); });
        } else if (name == "Output" || holds(kFree, name)) {
            fill_freely(made, value);
        } else {
            for (const auto& [tag, elements] : value.items()) {
                each(elements, [&](const Json& one) { made.children.push_back(feature(tag, one, "")); });
            }
        }
        return made;
    }

  private:
    template <class Action>
    static void each(const Json& value, Action action) {
        if (value.is_array() && !is_one_value(value)) {
            for (const auto& one : value) action(one);
        } else {
            action(value);
        }
    }

    void fail(std::string code, std::string text, std::string fix) {
        if (!problem_) problem_ = Problem{std::move(code), std::move(text), std::move(fix)};
    }

    /// All features with this name. Without a kind, of any kind that can stand inside another feature.
    [[nodiscard]] std::vector<const Json*> features(const std::string& kind, const std::string& name) const {
        std::vector<const Json*> found;
        for (const auto& one : catalogue_.features) {
            if (one["name"] == name && (kind.empty() || one["kind"] == kind)) found.push_back(&one);
        }
        return found;
    }

    void step(Element& all, const std::string& tag, const Json& value, const std::string& module) {
        Element made{.tag = tag, .attributes = {}, .text = {}, .children = {}};
        if (!value.is_object()) return fail("E-INPUT", "A step has no fields", "Give its sections by name");
        for (const auto& [name, one] : value.items()) {
            if (holds(kAttributes, name)) {
                made.attributes[name] = word(one);
            } else if (holds(kSections, name)) {
                made.children.push_back(section(name, one, module));
            } else {
                fail("E-NOTFOUND",
                     std::format("FEBio has no section {}{}", name, did_you_mean(name, kSections)),
                     "Use FEBio's own names");
            }
        }
        all.children.push_back(std::move(made));
    }

    /// An element that holds a feature, chosen by its type. `wanted` is the class that the outer feature
    /// needs.
    Element feature(const std::string& tag, const Json& value, const std::string& wanted) {
        Element made{.tag = tag, .attributes = {}, .text = {}, .children = {}};
        const auto kind = kKinds.find(tag);
        if (wanted.empty() && kind == kKinds.end()) {
            Names known;
            for (const auto& [name, ignored] : kKinds) known.push_back(name);
            fail("E-NOTFOUND", std::format("FEBio has no element {}{}", tag, did_you_mean(tag, known)),
                 "Use the names of a .feb file, such as body_load");
            return made;
        }
        if (!value.is_object()) {
            made.text = word(value);
            return made;
        }
        if (!value.contains("type")) {
            fill_freely(made, value);
            return made;
        }
        const auto type = word(value["type"]);
        const std::string kind_name = wanted.empty() ? kind->second : "";
        const auto found = features(kind_name, type);
        if (found.empty()) {
            Names known;
            for (const auto& one : catalogue_.features) {
                if (wanted.empty() ? one["kind"] == kind_name : one["base"] == wanted)
                    known.push_back(one["name"]);
            }
            fail("E-NOTFOUND", std::format("FEBio has no {} {}{}", tag, type, did_you_mean(type, known)),
                 std::format("Search with: matrix tool search {}", type));
            return made;
        }
        fill(made, value, found);
        return made;
    }

    void fill(Element& made, const Json& value, const std::vector<const Json*>& found) {
        for (const auto& [name, one] : value.items()) {
            const Json* setting = nullptr;
            const Json* part = nullptr;
            Names known;
            for (const auto* feature : found) {
                for (const auto& entry : (*feature)["settings"]) {
                    known.push_back(entry["name"]);
                    if (entry["name"] == name) setting = &entry;
                }
                for (const auto& entry : (*feature)["parts"]) {
                    known.push_back(entry["name"]);
                    if (entry["name"] == name) part = &entry;
                }
            }
            if (part != nullptr) {
                each(one, [&](const Json& inner) {
                    made.children.push_back(feature(name, inner, (*part)["holds"].get<std::string>()));
                });
            } else if (setting != nullptr && !setting->contains("attribute")) {
                each(one, [&](const Json& inner) { made.children.push_back(free_element(name, inner)); });
            } else if (setting != nullptr || holds(kAttributes, name)) {
                made.attributes[name] = word(one);
            } else {
                fail("E-NOTFOUND",
                     std::format("{} has no setting {}{}",
                                 made.tag + (value.contains("type") ? " " + word(value["type"]) : ""), name,
                                 did_you_mean(name, known)),
                     "Use FEBio's own names. matrix tool describe febio NAME lists them");
            }
        }
    }

    /// Without a check, for what FEBio does not list
    void fill_freely(Element& made, const Json& value) {
        for (const auto& [name, one] : value.items()) {
            if (name == "value" && is_one_value(one)) {
                made.text = word(one);
            } else if (holds(kAttributes, name) && is_one_value(one)) {
                made.attributes[name] = word(one);
            } else if (name == "var") {
                each(one, [&](const Json& inner) { made.children.push_back(feature(name, inner, "")); });
            } else {
                each(one, [&](const Json& inner) { made.children.push_back(free_element(name, inner)); });
            }
        }
    }
    Element free_element(const std::string& tag, const Json& value) {
        Element made{.tag = tag, .attributes = {}, .text = {}, .children = {}};
        if (value.is_object()) {
            fill_freely(made, value);
        } else {
            made.text = word(value);
        }
        return made;
    }

    const Catalogue& catalogue_;
    std::optional<Problem> problem_;
};

}  // namespace

const std::vector<std::string>& section_names() { return kSections; }
bool is_free(const std::string& section) { return holds(kFree, section); }

std::string kind_of(const std::string& tag) {
    const auto known = kKinds.find(tag);
    return known != kKinds.end() ? known->second : "";
}

Outcome<Element> build_section(const std::string& name, const Json& value, const std::string& module,
                               const Catalogue& catalogue) {
    if (!holds(kSections, name)) {
        return Problem{"E-NOTFOUND",
                       std::format("FEBio has no section {}{}", name, did_you_mean(name, kSections)),
                       "Use the sections of a .feb file, such as Loads"};
    }
    Builder builder(catalogue);
    auto made = builder.section(name, value, module);
    if (builder.problem()) return *builder.problem();
    return made;
}

}  // namespace matrix::febio
