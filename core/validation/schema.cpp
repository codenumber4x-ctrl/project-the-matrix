#include "core/validation/schema.hpp"

#include <algorithm>
#include <cmath>
#include <format>
#include <list>
#include <mutex>
#include <utility>

#include "core/pictures/picture.hpp"

namespace matrix::validation {
namespace {

const std::string kMuscle = std::format("[{}, {}]", kNeoHookean, kActive);

/// A value of a material becomes a block of a value and its source. Without the source it is refused.
Field with_source(Field about) {
    Field value{.name = "value", .kind = std::exchange(about.kind, "block"), .help = "Number and unit"};
    value.low = std::exchange(about.low, -kEndless);
    value.high = std::exchange(about.high, kEndless);
    about.fields = {std::move(value),
                    {.name = "source", .kind = "text", .help = "Where the value comes from, best as a link"},
                    {.name = "uncertainty",
                     .kind = "text",
                     .help = "How far the true value may be away",
                     .required = false}};
    return about;
}

Field part() {
    return {.name = "part",
            .kind = "block",
            .help = "The part to calculate",
            .fields = {
                {.name = "item", .kind = "item", .help = "A part of the project", .required = false},
                {.name = "name", .kind = "text", .help = "Name of the part", .unless = {"item"}},
                {.name = "file",
                 .kind = "path",
                 .help = "Its shape, an .stl or .obj file. Paths start at the folder of the study",
                 .unless = {"item"}},
                {.name = "units",
                 .kind = "choice",
                 .help = "Unit of the shape file",
                 .choices = {"mm", "cm", "m", "in", "inch"},
                 .unless = {"item"}},
                {.name = "credit",
                 .kind = "text",
                 .help = "Who made the shape. It is written into the results",
                 .required = false,
                 .unless = {"item"}},
            }};
}

/// What only one tool has. It stays in the file when the user takes another one.
Field section_of(const std::string& tool, std::vector<std::string> unless = {}) {
    return {.name = tool,
            .kind = "table",
            .help = std::format("Settings that only {} has, in its own words. Others leave them alone", tool),
            .required = false,
            .unless = std::move(unless)};
}

Field mesh(const std::vector<std::string>& meshers) {
    Field all{
        .name = "mesh",
        .kind = "block",
        .help = "The elements that fill the part",
        .fields =
            {
                {.name = "item", .kind = "item", .help = "A finished mesh of the project", .required = false},
                {.name = "file",
                 .kind = "path",
                 .help = "A finished .msh file, in place of a size",
                 .required = false,
                 .unless = {"item"}},
                {.name = "mesher",
                 .kind = "choice",
                 .help = "The program that makes the mesh",
                 .required = false,
                 .standard = meshers.empty() ? "" : meshers.front(),
                 .choices = meshers},
                {.name = "size",
                 .kind = "length",
                 .help = "Length of element edges. Without it, 1/20 of the diagonal of the shape",
                 .required = false,
                 .low = 0,
                 .unless = {"item", "file"}},
                {.name = "max_change",
                 .kind = "length",
                 .help = "How far the skin may move. Without it, 1/1000 of the diagonal of the shape",
                 .required = false,
                 .low = 0,
                 .unless = {"item", "file"}},
                {.name = "allow_holes",
                 .kind = "flag",
                 .help = "Run although the shape has holes. The mesher then closes them as it can",
                 .required = false,
                 .standard = "false"},
            },
        .required = false};
    for (const auto& mesher : meshers) all.fields.push_back(section_of(mesher));
    return all;
}

Field regions() {
    Field region{.name = "*", .kind = "block", .help = "A piece of the part, with a name of your own"};
    region.fields = {{.name = "along",
                      .kind = "number",
                      .help = "From here to there, as shares of the length: 0 is the low end, 1 the high end",
                      .low = 0,
                      .high = 1,
                      .with_limits = true,
                      .count = 2}};
    return {.name = "regions",
            .kind = "block",
            .help = "Pieces of the part, for holds, loads, and fibres",
            .fields = {std::move(region)}};
}

Field material() {
    const When muscle{"material.mechanical.model", {kMuscle}};
    Field mechanical{.name = "mechanical", .kind = "block", .help = "How it answers to force"};
    mechanical.fields = {
        {.name = "model",
         .kind = "choice",
         .help = "A simple solid, or one that also pulls along its fibres, for a muscle",
         .choices = {std::string(kNeoHookean), kMuscle}},
        {.name = "parameters",
         .kind = "block",
         .help = "Values of the model",
         .fields = {
             with_source({.name = "youngs_modulus",
                          .kind = "pressure",
                          .help = "Stiffness for small stretch",
                          .low = 0}),
             with_source({.name = "poisson_ratio",
                          .kind = "number",
                          .help = "How much it gets thinner when pulled. Near 0.5 it keeps its volume",
                          .low = -1,
                          .high = 0.5}),
             with_source({.name = "active_stress",
                          .kind = "pressure",
                          .help = "Largest pull of the fibres for each area",
                          .low = 0,
                          .when = muscle}),
             with_source({.name = "force_length_width",
                          .kind = "number",
                          .help = "How fast the pull falls away from the best length",
                          .required = false,
                          .standard = "0.45",
                          .low = 0,
                          .when = muscle}),
         }}};
    return {.name = "material",
            .kind = "block",
            .help = "What the part is made of",
            .fields = {
                {.name = "name", .kind = "text", .help = "Name of the material"},
                with_source({.name = "density", .kind = "density", .help = "Mass for each volume", .low = 0}),
                std::move(mechanical),
                {.name = "valid_for",
                 .kind = "block",
                 .help = "Where the values can be trusted. A run warns when the part leaves this range",
                 .fields = {{.name = "strain",
                             .kind = "number",
                             .help = "Smallest and largest share by which the length may change",
                             .count = 2}},
                 .required = false}}};
}

Field save() {
    return {
        .name = "save",
        .kind = "block",
        .help = "When results are kept. Without it, only at the end. A step lasts 1 s in all",
        .fields = {{.name = "every_steps",
                    .kind = "whole",
                    .help = "After so many steps",
                    .required = false,
                    .low = 1,
                    .high = 1e6,
                    .with_limits = true},
                   {.name = "every", .kind = "time", .help = "After so long", .required = false, .low = 0},
                   {.name = "at",
                    .kind = "time",
                    .help = "At these times",
                    .required = false,
                    .low = 0,
                    .count = 0}},
        .required = false};
}

Field steps(const std::vector<std::string>& solvers) {
    Field conditions{.name = "conditions", .kind = "list", .help = "What holds, moves, or loads the part"};
    conditions.fields = {
        {.name = "kind",
         .kind = "choice",
         .help = "What happens there",
         .choices = {"hold", "move", "load", "activation"}},
        {.name = "where",
         .kind = "text",
         .help = "Name of a region",
         .when = {"kind", {"hold", "move", "load"}}},
        {.name = "value",
         .kind = "length",
         .help = "Movement along x, y, and z",
         .count = 3,
         .when = {"kind", {"move"}}},
        {.name = "value",
         .kind = "force",
         .help = "Force along x, y, and z, shared by the whole region",
         .count = 3,
         .when = {"kind", {"load"}}},
        {.name = "value",
         .kind = "number",
         .help = "0 is a resting muscle, 1 a fully active one",
         .low = 0,
         .high = 1,
         .with_limits = true,
         .when = {"kind", {"activation"}}},
    };
    Field all{
        .name = "steps",
        .kind = "list",
        .help = "What is calculated. Only one step can be run so far",
        .fields = {
            {.name = "id", .kind = "text", .help = "Name of the step"},
            {.name = "solver", .kind = "choice", .help = "The program that solves it", .choices = solvers},
            {.name = "physics",
             .kind = "choice",
             .help = "What is calculated",
             .required = false,
             .standard = "[structure]",
             .choices = {"[structure]"}},
            {.name = "settings",
             .kind = "block",
             .help = "For the solver",
             .fields = {{.name = "steps",
                         .kind = "whole",
                         .help = "The load grows in this many steps",
                         .required = false,
                         .standard = "10",
                         .low = 1,
                         .high = 1e6,
                         .with_limits = true}},
             .required = false},
            std::move(conditions),
            save(),
            {.name = "raw",
             .kind = "table",
             .help = "Anything else the solver can do, in its own words, by section of its own file",
             .required = false}}};
    for (const auto& solver : solvers) all.fields.push_back(section_of(solver, {"raw"}));
    return all;
}

Field resources() {
    return {.name = "resources",
            .kind = "block",
            .help = "How much of the computer a run may use",
            .fields = {{.name = "cores",
                        .kind = "whole",
                        .help = "Processor cores",
                        .required = false,
                        .standard = "1",
                        .low = 1,
                        .high = 1e6,
                        .with_limits = true},
                       {.name = "time",
                        .kind = "time",
                        .help = "Longest time for the mesher and the solver together",
                        .required = false,
                        .standard = "60 min",
                        .low = 0}},
            .required = false};
}

Json as_json(const When& when) { return {{"field", when.field}, {"values", when.values}}; }

Json as_json(const Field& field) {
    Json out{{"name", field.name}, {"kind", field.kind}, {"help", field.help}, {"required", field.required}};
    if (const auto* dimension = find_dimension(field.kind)) out["dimension"] = dimension->powers;
    if (!field.standard.empty()) out["standard"] = field.standard;
    if (!field.choices.empty()) out["choices"] = field.choices;
    if (std::isfinite(field.low)) out["low"] = field.low;
    if (std::isfinite(field.high)) out["high"] = field.high;
    if (std::isfinite(field.low) || std::isfinite(field.high)) out["with_limits"] = field.with_limits;
    if (field.count != 1) out["count"] = field.count;
    if (!field.when.field.empty()) out["when"] = as_json(field.when);
    if (!field.needed_when.field.empty()) out["needed_when"] = as_json(field.needed_when);
    if (!field.unless.empty()) out["unless"] = field.unless;
    for (const auto& inner : field.fields) out["fields"].push_back(as_json(inner));
    return out;
}

struct OfferedTools {
    std::vector<std::string> meshers, solvers;

    std::vector<std::string>& of(ToolJob job) { return job == ToolJob::kMesher ? meshers : solvers; }
    bool operator==(const OfferedTools&) const = default;
};

std::mutex alone;  ///< for the tools and the fields made of them
OfferedTools& offered() {
    static OfferedTools tools;
    return tools;
}

Field make_study_fields(const OfferedTools& tools) {
    return {
        .name = "study",
        .kind = "block",
        .help = "What to calculate",
        .fields = {
            {.name = "format", .kind = "choice", .help = "Version of this kind of file", .choices = {"1"}},
            {.name = "study", .kind = "text", .help = "Name of the study: letters, digits, - and _"},
            {.name = "description", .kind = "text", .help = "What it is for", .required = false},
            part(),
            mesh(tools.meshers),
            regions(),
            material(),
            {.name = "fibres",
             .kind = "block",
             .help = "How the fibres of a muscle run",
             .fields = {{.name = "start", .kind = "text", .help = "Region where they start"},
                        {.name = "end", .kind = "text", .help = "Region where they end"}},
             .required = false,
             .needed_when = {"material.mechanical.model", {kMuscle}}},
            steps(tools.solvers),
            resources()}};
}

}  // namespace

void offer_tool(ToolJob job, const std::string& name) {
    const std::scoped_lock lock(alone);
    offered().of(job).push_back(name);
}

std::vector<std::string> offered_tools(ToolJob job) {
    const std::scoped_lock lock(alone);
    return offered().of(job);
}

const Field& study_fields() {
    static std::list<std::pair<OfferedTools, Field>> made;  // older ones may still be in use
    const std::scoped_lock lock(alone);
    if (made.empty() || made.back().first != offered()) {
        made.emplace_back(offered(), make_study_fields(offered()));
    }
    return made.back().second;
}

Outcome<Json> make_schema(const std::string& kind) {
    if (kind == "study") return as_json(study_fields());
    if (kind == "camera") return as_json(pictures::setup_fields());
    if (kind == "setup") return as_json(setup_fields());
    return Problem{"E-INPUT", std::format("There is no kind of file \"{}\"", kind),
                   "Use study, setup, or camera"};
}

const units::Dimension* find_dimension(std::string_view kind) {
    static const std::pair<std::string_view, units::Dimension> known[] = {
        {"number", units::kNone},
        {"length", units::kLength},
        {"mass", units::kMass},
        {"time", units::kTime},
        {"force", units::kForce},
        {"pressure", units::kPressure},
        {"temperature", units::kTemperature},
        {"density", units::kDensity},
        {"speed", {{1, 0, -1, 0, 0, 0, 0}}},
        {"stiffness", {{0, 1, -2, 0, 0, 0, 0}}},
        {"acceleration", {{1, 0, -2, 0, 0, 0, 0}}},
        {"viscosity", {{-1, 1, -1, 0, 0, 0, 0}}},
        {"conductivity", {{1, 1, -3, -1, 0, 0, 0}}},
        {"heat_capacity", {{2, 0, -2, -1, 0, 0, 0}}},
        {"heat_flux", {{0, 1, -3, 0, 0, 0, 0}}},
        {"flow_rate", {{3, 0, -1, 0, 0, 0, 0}}},
        {"acceleration", {{1, 0, -2, 0, 0, 0, 0}}},
        {"expansion", {{0, 0, 0, -1, 0, 0, 0}}}};
    const auto* found = std::ranges::find(known, kind, &std::pair<std::string_view, units::Dimension>::first);
    return found == std::end(known) ? nullptr : &found->second;
}

}  // namespace matrix::validation
