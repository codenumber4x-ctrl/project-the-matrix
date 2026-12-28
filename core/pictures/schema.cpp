#include "core/pictures/picture.hpp"

namespace matrix::pictures {
namespace {

using validation::Field;
using validation::kEndless;

Field text(const char* name, const char* help) {
    return {.name = name, .kind = "text", .help = help, .required = false};
}
Field number(const char* name, const char* help, const char* standard, double low, double high,
             const char* kind = "number") {
    return {.name = name,
            .kind = kind,
            .help = help,
            .required = false,
            .standard = standard,
            .low = low,
            .high = high,
            .with_limits = true};
}
Field length(const char* name, const char* help, const char* standard = "") {
    return {.name = name, .kind = "length", .help = help, .required = false, .standard = standard, .low = 0};
}
Field place(const char* name, const char* help) {
    return {.name = name, .kind = "length", .help = help, .required = false, .count = 3};
}
Field three(const char* name, const char* help) {
    return {.name = name, .kind = "number", .help = help, .required = false, .count = 3};
}
Field colour() {
    auto field = three("colour", "Shares of red, green, and blue, from 0 to 1");
    field.low = 0, field.high = 1, field.with_limits = true;
    return field;
}
Field own() {
    return {
        .name = "own", .kind = "table", .help = "Settings of a renderer, under its name", .required = false};
}
Field block(const char* name, const char* help, std::vector<Field> fields, const char* kind = "block") {
    return {.name = name, .kind = kind, .help = help, .fields = std::move(fields), .required = false};
}

Field camera() {
    Field kind{.name = "kind",
               .kind = "choice",
               .help = "Parallel shows no depth, as in a drawing",
               .required = false,
               .standard = "perspective",
               .choices = {"perspective", "parallel"}};
    Field view{.name = "view",
               .kind = "choice",
               .help = "From where, so that all parts are seen",
               .required = false,
               .standard = "front",
               .choices = {"front", "back", "left", "right", "above", "below", "corner"},
               .unless = {"place"}};
    return block(
        "camera", "Its place and lens",
        {kind, view, place("place", "Where it stands"), place("look_at", "What it looks at"),
         three("up", "Which direction is up in the picture"),
         length("focal_length", "Of the lens. Longer shows less, and larger", "50 mm"),
         length("film_width", "Of the film or sensor", "36 mm"),
         number("f_number", "Of the lens opening. Smaller blurs more. 0: all is sharp", "0", 0, 1000),
         length("focus", "Distance that is sharp. Without it, that of look_at"),
         length("height", "What a parallel camera sees. Without it, all parts"),
         block("path", "Places at certain times. The camera moves evenly between them",
               {{.name = "time", .kind = "time", .help = "When it is here"},
                {.name = "place", .kind = "length", .help = "Where it stands", .count = 3},
                {.name = "look_at", .kind = "length", .help = "What it looks at", .count = 3}},
               "list"),
         own()});
}

Field lights() {
    const validation::When has_place{"kind", {"point", "area"}}, is_area{"kind", {"area"}};
    auto from = three("from", "Direction to the sun");
    from.when = {"kind", {"sun"}};
    auto where = place("place", "Where the lamp is");
    where.required = true, where.when = has_place;
    auto look_at = place("look_at", "Where an area lamp points. Without it, at the parts");
    look_at.when = is_area;
    auto size = length("size", "Side of an area lamp", "0.5 m");
    size.when = is_area;
    Field file{.name = "file",
               .kind = "path",
               .help = "Picture of the surroundings, .exr or .hdr",
               .when = {"kind", {"surroundings"}}};
    return block("lights", "All light in the picture",
                 {{.name = "kind",
                   .kind = "choice",
                   .help = "What gives the light",
                   .choices = {"sky", "sun", "point", "area", "surroundings"}},
                  number("strength", "1 makes a white surface white. For a lamp at a place, 1 m away", "1", 0,
                         kEndless),
                  colour(),
                  from,
                  where,
                  look_at,
                  size,
                  file,
                  own()},
                 "list");
}

}  // namespace

const Field& setup_fields() {
    static const Field all{
        .name = "camera",
        .kind = "block",
        .help = "A picture of the project",
        .fields = {
            {.name = "format", .kind = "choice", .help = "Version of this kind of file", .choices = {"1"}},
            {.name = "name", .kind = "text", .help = "Name of the camera"},
            text("renderer", "The program that makes the picture. Without it, the standard one"),
            camera(),
            lights(),
            block("parts", "What is shown. Without it, all parts of the project",
                  {{.name = "part", .kind = "text", .help = "A part of the project"},
                   text("look", "bone, skin, metal, ..., or a material with optical values")},
                  "list"),
            block("value", "Colours that show a value of a run",
                  {text("field", "Such as stress. Without it, the look of the part"),
                   text("part", "x, y, z, or size of a movement. xx to xz of a stress"),
                   {.name = "colours",
                    .kind = "text",
                    .help = "viridis, inferno, grey, or two sided",
                    .required = false,
                    .standard = "viridis"},
                   {.name = "smallest",
                    .kind = "number",
                    .help = "Value of the first colour, in SI units",
                    .required = false},
                   {.name = "largest",
                    .kind = "number",
                    .help = "Value of the last colour, in SI units",
                    .required = false},
                   number("moved", "Shows the movement this many times", "1", 0, kEndless)}),
            block("quality", "Size and care",
                  {number("width", "In points", "1280", 1, 16384, "whole"),
                   number("height", "In points", "720", 1, 16384, "whole"),
                   number("rays", "For each point. More give less noise", "64", 1, 1048576, "whole"),
                   number("bounces", "How often light is followed from surface to surface", "8", 1, 1024,
                          "whole"),
                   number("seed", "Another number gives other noise", "0", 0, 1e9, "whole"),
                   number("exposure", "Each step of 1 doubles the brightness of the .png", "0", -20, 20),
                   {.name = "remove_noise",
                    .kind = "flag",
                    .help = "Clean the finished picture",
                    .required = false,
                    .standard = "false"}}),
            block("series", "Pictures over time",
                  {{.name = "from", .kind = "time", .help = "The first moment", .required = false},
                   {.name = "to", .kind = "time", .help = "The last moment", .required = false},
                   {.name = "every",
                    .kind = "time",
                    .help = "Time between two pictures. Without it, each saved moment",
                    .required = false,
                    .low = 0},
                   number("each", "2 takes only each second saved moment", "1", 1, 1e6, "whole")}),
            own()}};
    return all;
}

}  // namespace matrix::pictures
