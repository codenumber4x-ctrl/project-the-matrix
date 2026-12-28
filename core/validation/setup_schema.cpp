#include <map>
#include <mutex>

#include "core/validation/schema.hpp"
#include "core/validation/setup.hpp"

namespace matrix::validation {
namespace {

/// A tool may have what only it knows, in its own words, under its own name.
Field tool_section(std::string help) {
    return {.name = "*", .kind = "table", .help = std::move(help), .required = false};
}

Field parts() {
    return {.name = "parts",
            .kind = "list",
            .help = "The parts to calculate, each with its material",
            .fields = {{.name = "item", .kind = "item", .help = "A part of the project"},
                       {.name = "mesh",
                        .kind = "item",
                        .help = "One of its meshes. Without it, the last one that fits its shape",
                        .required = false},
                       {.name = "material",
                        .kind = "text",
                        .help = "Name of a material of this study",
                        .required = false},
                       {.name = "rigid",
                        .kind = "flag",
                        .help = "The part moves, but keeps its shape",
                        .required = false,
                        .standard = "false"}},
            .unless = {"model_file"}};
}

Field materials() {
    Field one{.name = "*", .kind = "block", .help = "A material, with a name of your own", .required = false};
    one.fields = {
        {.name = "density", .kind = "density", .help = "Mass for each volume", .required = false, .low = 0},
        {.name = "youngs_modulus",
         .kind = "pressure",
         .help = "Stiffness for small stretch",
         .required = false,
         .low = 0},
        {.name = "poisson_ratio",
         .kind = "number",
         .help = "How much it gets thinner when pulled",
         .required = false,
         .low = -1,
         .high = 0.5},
        {.name = "viscosity",
         .kind = "viscosity",
         .help = "How thick a fluid is",
         .required = false,
         .low = 0},
        {.name = "conductivity",
         .kind = "conductivity",
         .help = "How well it leads heat",
         .required = false,
         .low = 0},
        {.name = "heat_capacity",
         .kind = "heat_capacity",
         .help = "Heat that warms one kilogram by one kelvin",
         .required = false,
         .low = 0},
        {.name = "source", .kind = "text", .help = "Where the values come from", .required = false},
        tool_section("A material of this tool, with all its settings")};
    return {.name = "materials",
            .kind = "block",
            .help = "What the parts are made of",
            .fields = {std::move(one)},
            .required = false};
}

Field curves() {
    Field one{.name = "*", .kind = "block", .help = "A curve, with a name of your own", .required = false};
    one.fields = {{.name = "points", .kind = "list", .help = "Pairs of a time and a number"},
                  {.name = "shape",
                   .kind = "choice",
                   .help = "How it runs between the points",
                   .required = false,
                   .standard = "straight",
                   .choices = {"straight", "steps", "smooth"}}};
    return {.name = "curves",
            .kind = "block",
            .help = "How values change over time",
            .fields = {std::move(one)},
            .required = false};
}

Field conditions(std::string help) {
    Field all{.name = "conditions", .kind = "list", .help = std::move(help)};
    all.required = false;
    const auto of = [](std::string kind) { return When{"kind", {std::move(kind)}}; };
    const auto kinds = condition_kinds();
    std::vector<std::string> placed;
    for (const auto& kind : kinds) placed.push_back(kind.name);
    auto names = placed;
    names.emplace_back("feature");
    all.fields = {
        {.name = "kind",
         .kind = "choice",
         .help = "What happens there. A feature is anything that only the tool has",
         .choices = std::move(names)},
        {.name = "name", .kind = "text", .help = "A name of your own", .required = false},
        {.name = "where",
         .kind = "text",
         .help = "A region or part. Two for a contact",
         .required = false,
         .needed_when = {"kind", std::move(placed)}},
        {.name = "axes",
         .kind = "choice",
         .help = "Directions that are held",
         .required = false,
         .standard = "xyz",
         .choices = {"xyz", "xy", "xz", "yz", "x", "y", "z"},
         .when = of("hold")},
        {.name = "how",
         .kind = "choice",
         .help = "Whether the two surfaces slide or stay fixed to each other",
         .required = false,
         .standard = "sliding",
         .choices = {"sliding", "tied"},
         .when = of("contact")},
        {.name = "friction",
         .kind = "number",
         .help = "Sideways force as a share of the pressing force",
         .required = false,
         .standard = "0",
         .low = 0,
         .with_limits = true,
         .when = of("contact")},
        {.name = "over_time",
         .kind = "text",
         .help =
             "A curve that the value is multiplied by. Without it, the value grows evenly to its full size",
         .required = false}};
    for (const auto& kind : kinds) {
        if (kind.quantity.empty()) continue;
        all.fields.push_back({.name = "value",
                              .kind = kind.quantity,
                              .help = kind.help,
                              .count = static_cast<std::size_t>(kind.count),
                              .when = of(kind.name)});
    }
    all.fields.push_back(tool_section("What only this tool has for it"));  // last: "*" fits any name
    return all;
}

Field steps() {
    Field settings{.name = "settings", .kind = "block", .help = "For every solver"};
    settings.required = false;
    settings.fields = {{.name = "steps",
                        .kind = "whole",
                        .help = "It is solved in this many small steps, or in more where it must",
                        .required = false,
                        .standard = "10",
                        .low = 1,
                        .high = 1e6,
                        .with_limits = true},
                       {.name = "dynamic",
                        .kind = "flag",
                        .help = "Mass resists a change of speed",
                        .required = false,
                        .standard = "false"}};
    return {.name = "steps",
            .kind = "list",
            .help = "What is calculated, one after the other",
            .fields = {{.name = "id", .kind = "text", .help = "Name of the step"},
                       {.name = "solver", .kind = "text", .help = "The tool that solves it"},
                       {.name = "physics",
                        .kind = "text",
                        .help = "What is calculated: structure, or a kind of physics of the solver",
                        .required = false,
                        .standard = "structure"},
                       {.name = "steady",
                        .kind = "flag",
                        .help = "No time passes. Steps are then rounds until nothing changes",
                        .required = false,
                        .standard = "false"},
                       {.name = "end_time",
                        .kind = "time",
                        .help = "How long the step lasts",
                        .required = false,
                        .standard = "1 s",
                        .low = 0},
                       std::move(settings),
                       conditions("What acts in this step only"),
                       tool_section("Settings that only this tool has")}};
}

Field outputs() {
    return {.name = "outputs",
            .kind = "block",
            .help = "What is saved, and when",
            .fields =
                {{.name = "values",
                  .kind = "list",
                  .help = "Names such as movement, stress, strain, reaction, or contact pressure",
                  .required = false},
                 {.name = "every_steps",
                  .kind = "whole",
                  .help = "Saves every so many steps, or rounds of a steady solver",
                  .required = false,
                  .standard = "1",
                  .low = 1,
                  .high = 1e6,
                  .with_limits = true,
                  .unless = {"every", "at"}},
                 {.name = "every",
                  .kind = "time",
                  .help = "Saves at even times",
                  .required = false,
                  .low = 0,
                  .unless = {"at"}},
                 {.name = "at", .kind = "time", .help = "Saves at these times", .required = false, .low = 0},
                 tool_section("More values, in the words of this tool")},
            .required = false};
}

Field shared(const std::string& name) {
    for (const auto& field : study_fields().fields) {
        if (field.name == name) return field;
    }
    return {};
}

Field make_setup_fields() {
    return {.name = "study",
            .kind = "block",
            .help = "What to calculate, for several parts",
            .fields = {shared("format"),
                       shared("study"),
                       shared("description"),
                       parts(),
                       {.name = "model_file",
                        .kind = "path",
                        .help = "A file of the solver, for its mesh and its named regions, in place of parts",
                        .required = false},
                       materials(),
                       curves(),
                       conditions("What acts in every step"),
                       steps(),
                       outputs(),
                       shared("resources")}};
}

}  // namespace

std::vector<std::pair<std::string, units::Dimension>> setup_material_fields() {
    std::vector<std::pair<std::string, units::Dimension>> fields;
    const auto all = materials();
    for (const auto& field : all.fields.front().fields) {
        if (const auto* unit = find_dimension(field.kind)) fields.emplace_back(field.name, *unit);
    }
    return fields;
}

const Field& setup_fields() {
    // A solver may add kinds of conditions. Readers keep pointers into the old form, so it stays.
    static std::mutex lock;
    static std::map<std::size_t, Field> made;
    const std::scoped_lock held(lock);
    const auto count = condition_kinds().size();
    const auto found = made.find(count);
    return found != made.end() ? found->second : made.emplace(count, make_setup_fields()).first->second;
}

}  // namespace matrix::validation
