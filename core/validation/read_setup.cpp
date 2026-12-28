#include <algorithm>
#include <cmath>
#include <format>
#include <set>

#include "core/commands/closest.hpp"
#include "core/files/atomic_write.hpp"
#include "core/files/yaml.hpp"
#include "core/validation/block.hpp"

namespace matrix::validation {
namespace {

namespace fs = std::filesystem;

template <class List>
std::vector<std::string> names_of(const List& list) {
    std::vector<std::string> names;
    for (const auto& one : list) names.push_back(one.name);
    return names;
}

bool holds(const std::vector<std::string>& names, const std::string& name) {
    return std::ranges::find(names, name) != names.end();
}

/// The mesh that was made last and still fits.
const Item* mesh_of(const Item& part, const Surroundings& project) {
    const Item* found = nullptr;
    for (const auto& item : project.items) {
        const bool fits = item.state != "out_of_date" && item.state != "failed" && item.state != "missing";
        if (item.kind == "mesh" && item.parent == part.id && fits) found = &item;
    }
    return found;
}

/// A material of the project, by its ID or name. Its file holds the values of all kinds of physics.
std::optional<SetupMaterial> project_material(const std::string& name, const Surroundings& project) {
    const auto item = std::ranges::find_if(project.items, [&](const Item& one) {
        return one.kind == "material" && (one.id == name || one.name == name);
    });
    if (item == project.items.end()) return std::nullopt;
    const auto text = files::read_all(project.folder / item->file);
    if (!text) return std::nullopt;
    const auto content = yaml::read(text.value(), item->file);
    if (!content || !content.value().is_object()) return std::nullopt;
    SetupMaterial material;
    material.name = item->name;
    const auto take = [&](const std::string& field, const units::Dimension& unit, const yaml::Path& path) {
        const auto* value = yaml::find(content.value(), path);
        if (value != nullptr && value->is_object()) value = yaml::find(*value, {"value"});
        if (value == nullptr) return;
        const auto read =
            units::parse_quantity(value->is_string() ? value->get<std::string>() : value->dump(), unit);
        if (read) material.values[field] = read.value().si;
    };
    for (const auto& [field, unit] : setup_material_fields()) {
        take(field, unit, {field});
        for (const char* physics : {"mechanical", "thermal", "fluid"}) {
            take(field, unit, {physics, "parameters", field});
            take(field, unit, {physics, field});
        }
    }
    for (const auto& [section, value] : content.value().items()) {
        if (value.is_object() && value.contains("type")) material.tools[section] = value;
    }
    return material;
}

/// The part may have got its material in the project.
void find_material(SetupPart& part, Setup& setup, const Surroundings& project) {
    if (part.material.empty()) {
        const auto item = std::ranges::find(project.items, part.item, &Item::id);
        if (item == project.items.end() || !item->settings.is_object()) return;
        part.material = item->settings.value("material", "");
    }
    if (part.material.empty() || holds(names_of(setup.materials), part.material)) return;
    auto found = project_material(part.material, project);
    if (!found) return;
    part.material = found->name;
    if (!holds(names_of(setup.materials), found->name)) setup.materials.push_back(std::move(*found));
}

void check_material(Block& one, const SetupPart& part, const Setup& setup) {
    const auto known = names_of(setup.materials);
    if (part.material.empty() && !part.rigid && !setup.space) {
        one.note("material", std::format("\"{}\" has no material", part.name), "Name one of materials");
    } else if (!part.material.empty() && !holds(known, part.material)) {
        one.note(
            "material",
            std::format("There is no material \"{}\"{}", part.material, did_you_mean(part.material, known)),
            "Add it under materials, or to the project", "E-NOTFOUND");
    }
}

void read_parts(Block& top, Setup& setup, const Surroundings& project) {
    std::set<std::string> items;
    for (auto& one : top.list("parts")) {
        SetupPart part;
        const bool named = one.has("mesh");
        const auto* item = item_in(one, "item", "part", project);
        const auto* mesh = named ? item_in(one, "mesh", "mesh", project) : nullptr;
        if (item != nullptr) {
            part.name = item->name;
            part.item = item->id;
            part.shape = project.folder / item->file;
            if (!named) mesh = mesh_of(*item, project);
            if (!named && mesh == nullptr && !setup.space) {  // a flow gets cells around the part
                one.note("item", std::format("\"{}\" has no mesh that fits its shape", item->name),
                         "Mesh it first", "E-MESH");
            }
            if (!items.insert(item->id).second) {
                one.note("item", std::format("\"{}\" is there twice", item->name), "Remove one");
            }
        }
        if (mesh != nullptr) {
            part.mesh = mesh->id;
            part.mesh_unit = mesh->settings.value("units", "m");
            part.mesh_file = file_of(one, named ? "mesh" : "item", *mesh, project);
        }
        part.rigid = one.flag("rigid");
        part.material = one.text("material");
        find_material(part, setup, project);
        check_material(one, part, setup);
        one.finish();
        setup.parts.push_back(std::move(part));
    }
}

void read_materials(Block& top, Setup& setup) {
    auto materials = top.block("materials");
    if (!materials) return;
    for (const auto& name : materials->names()) {
        auto one = materials->block(name);
        if (!one) continue;
        SetupMaterial material;
        material.name = name;
        for (const auto& field : one->names()) {
            if (one->is_quantity(field)) material.values[field] = one->quantity(field);
        }
        static_cast<void>(one->text("source"));  // only checked
        material.tools = one->tool_sections();
        one->finish();
        setup.materials.push_back(std::move(material));
    }
}

std::vector<std::string> sides_beside(const FlowSpace& space) {
    std::vector<std::string> names;
    for (std::size_t axis = 0; axis < 3 && !space.inside; ++axis) {
        if (axis == space.axis) continue;
        for (const char* end : {"low", "high"}) names.push_back(std::format("{}_{}", "xyz"[axis], end));
    }
    return names;
}

void read_sides(Block& block, FlowSpace& space) {
    space.sides = {{kInlet, kInlet}, {kOutlet, kOutlet}};
    const auto known = sides_beside(space);
    for (const auto& name : known) space.sides.push_back({name, "wall"});
    auto sides = block.has("sides") ? block.block("sides") : std::nullopt;
    if (!sides) return;
    for (const auto& name : sides->names()) {
        const auto kind = sides->text(name);
        const auto side = std::ranges::find(space.sides, name, &SpaceSide::name);
        if (!holds(known, name)) {
            sides->note(name, std::format("The space has no side \"{}\"{}", name, did_you_mean(name, known)),
                        space.inside ? "Inside a part there are only the inlet and the outlet"
                                     : "Name one beside the flow, such as " + known.front());
        } else if (!kind.empty()) {
            side->kind = kind;
        }
    }
    sides->finish();
}

void read_space(Block& top, Setup& setup) {
    if (!top.has("space")) return;
    auto block = top.block("space");
    if (!block) return;
    auto& space = setup.space.emplace();
    space.fluid = block->text("fluid");
    const auto known = names_of(setup.materials);
    if (!space.fluid.empty() && !holds(known, space.fluid)) {
        block->note(
            "fluid",
            std::format("There is no material \"{}\"{}", space.fluid, did_you_mean(space.fluid, known)),
            "Add it under materials", "E-NOTFOUND");
    }
    space.inside = block->text("flow") == "inside";
    const auto direction = block->text("direction");
    space.backwards = direction.starts_with('-');
    if (!direction.empty()) space.axis = static_cast<std::size_t>(direction.back() - 'x');
    if (block->has("box")) {
        const auto size = block->row("box").value_or(std::vector<double>(3));
        std::ranges::copy(size, space.size_of_box_m.emplace().begin());
    } else {
        space.before_m = block->quantity("before");
        space.behind_m = block->quantity("behind");
        if (!space.inside) space.beside_m = block->quantity("beside");
        if (!top.has("parts")) block->note("box", "The space has no size", "Give its box, or name parts");
    }
    read_sides(*block, space);
    if (auto cells = block->block("cells")) {
        space.size_m = cells->quantity("size");
        space.finer_at_parts = cells->whole("finer_at_parts");
        space.layers = cells->whole("layers");
        cells->finish();
    }
    space.averaged = block->text("turbulence") == "averaged";
    space.start_K = block->quantity("temperature");
    if (block->has("gravity")) {
        const auto gravity = block->row("gravity").value_or(std::vector<double>(3));
        std::ranges::copy(gravity, space.gravity.begin());
    }
    block->finish();
    for (const auto& side : space.sides) setup.sides.push_back(side.name);
}

void read_curves(Block& top, Setup& setup) {
    auto curves = top.block("curves");
    if (!curves) return;
    for (const auto& name : curves->names()) {
        auto one = curves->block(name);
        if (!one) continue;
        SetupCurve curve{name, one->pairs("points"), one->text("shape")};
        const auto falls = [](const auto& a, const auto& b) { return b[0] <= a[0]; };
        if (one->has("points") && curve.points.empty()) {
            one->note("points", "A curve needs points", "Such as [[0 s, 0], [1 s, 1]]");
        } else if (std::ranges::adjacent_find(curve.points, falls) != curve.points.end()) {
            one->note("points", "The times of the curve do not rise",
                      "Give each point a later time than the one before");
        }
        one->finish();
        setup.curves.push_back(std::move(curve));
    }
}

/// Each must be a region or part of this study, by its name or ID. Afterwards it is the name.
void find_where(Block& one, SetupCondition& condition, Setup& setup, const Surroundings& project) {
    if (!setup.model_file.empty()) return;  // its solver knows them
    auto known = names_of(setup.parts);
    known.insert(known.end(), setup.sides.begin(), setup.sides.end());
    for (const auto& item : project.items) {
        if (item.kind == "region") known.push_back(item.name);
    }
    for (auto& name : condition.where) {
        if (holds(setup.sides, name)) continue;
        const auto part = std::ranges::find(setup.parts, name, &SetupPart::item);
        if (part != setup.parts.end()) name = part->name;
        const auto region = std::ranges::find_if(project.items, [&](const Item& item) {
            return item.kind == "region" && (item.name == name || item.id == name);
        });
        if (region != project.items.end()) {
            if (std::ranges::find(setup.parts, region->parent, &SetupPart::item) != setup.parts.end()) {
                name = region->name;
                if (std::ranges::find(setup.regions, region->id, &SetupRegion::item) == setup.regions.end()) {
                    setup.regions.push_back(
                        {region->name, region->id, region->parent, project.folder / region->file});
                }
                continue;
            }
            one.note("where", std::format("The region \"{}\" is on a part that is not in this study", name),
                     "Add the part, or choose another region");
        } else if (!holds(names_of(setup.parts), name)) {
            one.note("where", std::format("There is no region \"{}\"{}", name, did_you_mean(name, known)),
                     "Name it first", "E-NOTFOUND");
        }
    }
}

void read_contact(Block& one, SetupCondition& condition) {
    condition.how = one.text("how");
    condition.friction = one.quantity("friction");
}

void needs_two(Block& one, const SetupCondition& condition) {
    if (one.has("where") && condition.where.size() != 2) {
        one.note("where", std::format("A {} is between two regions", condition.kind),
                 "Name two, such as [bone, cartilage]");
    }
}

SetupCondition read_condition(Block& one, Setup& setup, const Surroundings& project,
                              std::set<std::string>& names) {
    SetupCondition condition;
    condition.kind = one.text("kind");
    condition.name = one.text("name");
    condition.where = one.free_words("where");
    if (condition.kind == "hold") condition.axes = one.text("axes");
    const auto kinds = condition_kinds();
    const auto kind = std::ranges::find(kinds, condition.kind, &ConditionKind::name);
    if (kind != kinds.end() && !kind->quantity.empty()) {
        if (kind->count == 1) {
            condition.value = {one.quantity("value")};
        } else {
            condition.value = one.row("value").value_or(std::vector<double>(3));
        }
    }
    if (condition.kind == "contact") read_contact(one, condition);
    if (condition.kind == "contact" || condition.kind == "spring") needs_two(one, condition);
    condition.over_time = one.text("over_time");
    const auto curves = names_of(setup.curves);
    if (!condition.over_time.empty() && !holds(curves, condition.over_time)) {
        one.note("over_time",
                 std::format("There is no curve \"{}\"{}", condition.over_time,
                             did_you_mean(condition.over_time, curves)),
                 "Add it under curves", "E-NOTFOUND");
    }
    condition.tools = one.tool_sections();
    if (condition.kind == "feature" && condition.tools.empty()) {
        one.note("kind", "A feature needs the section of a tool that says which one",
                 "Add the name of the solver, with a block of fields");
    }
    if (condition.name.empty()) condition.name = std::format("{} {}", condition.kind, names.size() + 1);
    if (!names.insert(condition.name).second) {
        one.note("name", std::format("There are two conditions \"{}\"", condition.name), "Rename one");
    }
    find_where(one, condition, setup, project);
    one.finish();
    return condition;
}

std::vector<SetupCondition> read_conditions(Block& block, Setup& setup, const Surroundings& project,
                                            std::set<std::string>& names) {
    std::vector<SetupCondition> all;
    if (!block.has("conditions")) return all;
    for (auto& one : block.list("conditions")) all.push_back(read_condition(one, setup, project, names));
    return all;
}

void read_steps(Block& top, Setup& setup, const Surroundings& project, std::set<std::string>& names) {
    std::set<std::string> ids;
    for (auto& one : top.list("steps")) {
        SetupStep step;
        step.id = one.text("id");
        if (!step.id.empty() && !ids.insert(step.id).second) {
            one.note("id", std::format("There are two steps \"{}\"", step.id), "Rename one");
        }
        step.solver = one.text("solver");
        step.physics = one.text("physics");
        if (!setup.steps.empty() && step.solver != setup.steps.front().solver) {
            one.note("solver", "The steps have different solvers", "One study has one solver so far");
        }
        if (!setup.steps.empty() && step.physics != setup.steps.front().physics) {
            one.note("physics", "The steps have different physics", "Give all steps the same");
        }
        step.steady = one.flag("steady");
        step.end_time_s = step.steady ? 0.0 : one.quantity("end_time");
        if (auto settings = one.block("settings")) {
            step.steps = settings->whole("steps");
            step.dynamic = settings->flag("dynamic");
            settings->finish();
        }
        step.conditions = read_conditions(one, setup, project, names);
        step.tools = one.tool_sections();
        one.finish();
        setup.steps.push_back(std::move(step));
    }
    if (setup.steps.empty() && top.has("steps")) top.note("steps", "The study has no steps", "Add one");
}

void read_outputs(Block& top, Setup& setup) {
    auto one = top.block("outputs");
    if (!one) return;
    auto& outputs = setup.outputs;
    outputs.values = one->free_words("values");
    const bool by_time = one->has("every") || one->has("at");
    if (one->has("every")) outputs.every_s = one->quantity("every");
    if (one->has("at")) outputs.at_s = one->free_row("at");
    outputs.every_steps = by_time ? 0 : one->whole("every_steps");
    outputs.tools = one->tool_sections();
    const double end = setup.end_s();
    if (by_time && end <= 0.0) {
        one->note(one->has("at") ? "at" : "every", "No time passes in a steady step",
                  "Use every_steps, which then counts rounds");
    }
    if (std::ranges::adjacent_find(outputs.at_s, std::ranges::greater_equal{}) != outputs.at_s.end()) {
        one->note("at", "The times do not rise", "Give them in order, and each once");
    } else if (end > 0.0 && !outputs.at_s.empty() && outputs.at_s.back() > end * (1 + 1e-9)) {
        one->note("at", std::format("{:g} s is after the end at {:g} s", outputs.at_s.back(), end),
                  "Give times within the steps");
    }
    constexpr double kMost = 1e5;
    if (outputs.every_s > 0.0 && end / outputs.every_s > kMost) {
        one->note("every", "This would save more than 100,000 times", "Give a longer time");
        outputs.every_s = 0.0;
    }
    one->finish();
}

}  // namespace

void read_setup(Block& top, Study& study, const fs::path& folder, const Surroundings& project) {
    auto& setup = study.setup.emplace();
    if (top.has("model_file")) {
        const auto name = top.text("model_file");
        setup.model_file = (folder / name).lexically_normal();
        std::error_code ignored;
        if (!name.empty() && !fs::is_regular_file(setup.model_file, ignored)) {
            top.note("model_file", std::format("There is no file {}", setup.model_file.string()),
                     "Paths start at the folder of the study", "E-NOTFOUND");
        }
    }
    read_materials(top, setup);
    read_space(top, setup);
    read_curves(top, setup);
    if (!top.has("model_file")) read_parts(top, setup, project);
    std::set<std::string> names;
    setup.conditions = read_conditions(top, setup, project, names);
    read_steps(top, setup, project, names);
    read_outputs(top, setup);
    if (!setup.steps.empty()) {
        study.step = setup.steps.front().id;
        study.solver = setup.steps.front().solver;
        study.physics = {setup.steps.front().physics};
    }
    // In the words of a study with one part, for those who only need that
    study.save = {setup.outputs.every_steps, setup.outputs.every_s, setup.outputs.at_s};
    if (setup.parts.empty() && setup.space) study.part = "the space";
    for (const auto& part : setup.parts) study.part += (study.part.empty() ? "" : ", ") + part.name;
}

}  // namespace matrix::validation
