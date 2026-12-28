#include "core/validation/schema.hpp"

#include <algorithm>
#include <cmath>
#include <format>
#include <utility>

namespace matrix::validation {
namespace {

const std::string kMuscle = std::format("[{}, {}]", kNeoHookean, kActive);

}  // namespace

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

}  // namespace

Field part_fields() {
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

namespace {

Field mesh() {
    return {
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
                 .standard = "ftetwild",
                 .choices = {"ftetwild"}},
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

Field steps() {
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
    return {
        .name = "steps",
        .kind = "list",
        .help = "What is calculated. Only one step can be run so far",
        .fields = {
            {.name = "id", .kind = "text", .help = "Name of the step"},
            {.name = "solver", .kind = "choice", .help = "The program that solves it", .choices = {"febio"}},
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
            {.name = "raw",
             .kind = "table",
             .help = "Anything else the solver can do, in its own words, by section of its own file",
             .required = false}}};
}

}  // namespace

Field resource_fields() {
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

namespace {

Json as_json(const When& when) { return {{"field", when.field}, {"values", when.values}}; }

Json as_json(const Field& field) {
    Json out{{"name", field.name}, {"kind", field.kind}, {"help", field.help}, {"required", field.required}};
    if (const auto* dimension = find_dimension(field.kind)) out["dimension"] = dimension->powers;
    if (!field.standard.empty()) out["standard"] = field.standard;
    if (!field.choices.empty()) out["choices"] = field.choices;
    if (std::isfinite(field.low)) out["low"] = field.low;
    if (std::isfinite(field.high)) out["high"] = field.high;
    if (std::isfinite(field.low) || std::isfinite(field.high)) out["with_limits"] = field.with_limits;
    if (field.count > 1) out["count"] = field.count;
    if (!field.when.field.empty()) out["when"] = as_json(field.when);
    if (!field.needed_when.field.empty()) out["needed_when"] = as_json(field.needed_when);
    if (!field.unless.empty()) out["unless"] = field.unless;
    for (const auto& inner : field.fields) out["fields"].push_back(as_json(inner));
    return out;
}

}  // namespace

const Field& study_fields() {
    static const Field all{
        .name = "study",
        .kind = "block",
        .help = "What to calculate",
        .fields = {
            {.name = "format", .kind = "choice", .help = "Version of this kind of file", .choices = {"1"}},
            {.name = "study", .kind = "text", .help = "Name of the study: letters, digits, - and _"},
            {.name = "description", .kind = "text", .help = "What it is for", .required = false},
            part_fields(),
            mesh(),
            regions(),
            material(),
            {.name = "fibres",
             .kind = "block",
             .help = "How the fibres of a muscle run",
             .fields = {{.name = "start", .kind = "text", .help = "Region where they start"},
                        {.name = "end", .kind = "text", .help = "Region where they end"}},
             .required = false,
             .needed_when = {"material.mechanical.model", {kMuscle}}},
            steps(),
            resource_fields()}};
    return all;
}

Outcome<Json> make_schema(const std::string& kind) {
    if (kind == "study") return as_json(study_fields());
    if (kind == "flow study") return as_json(flow_fields());
    return Problem{"E-INPUT", std::format("There is no kind of file \"{}\"", kind),
                   "Use study or flow study"};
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
        {"speed", {{1, 0, -1}}},
        {"flow rate", {{3, 0, -1}}},
        {"acceleration", {{1, 0, -2}}},
        {"viscosity", {{-1, 1, -1}}},
        {"heat capacity", {{2, 0, -2, -1}}},
        {"heat conductivity", {{1, 1, -3, -1}}},
        {"heat flux", {{0, 1, -3}}},
        {"expansion", {{0, 0, 0, -1}}}};
    const auto* found = std::ranges::find(known, kind, &std::pair<std::string_view, units::Dimension>::first);
    return found == std::end(known) ? nullptr : &found->second;
}

}  // namespace matrix::validation
