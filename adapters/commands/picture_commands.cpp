#include <algorithm>
#include <cstdio>
#include <format>

#include "adapters/commands/result_inputs.hpp"
#include "adapters/commands/tool_commands.hpp"
#include "adapters/paraview/filters.hpp"
#include "core/units/quantity.hpp"

namespace matrix {
namespace {

namespace fs = std::filesystem;
using namespace inputs;
using results::Run;

Outcome<Result> save_picture(Session& session, const Json& inputs, Progress& progress) {
    const auto place = place_of(session, text(inputs, "run"));
    if (!place) return place.problem();
    const auto target = text(inputs, "target");
    for (const auto& file : {target, text(inputs, "state")}) {
        if (const auto stop = would_replace(inputs, file)) return *stop;
    }
    paraview::Picture picture;
    picture.source = place.value().string();
    picture.target = target;
    picture.field = text(inputs, "field");
    if (fs::is_directory(place.value())) {
        const auto run = Run::open(place.value());
        if (!run) return run.problem();
        picture.source = run.value().file().string();
        picture.run = run.value().id();
        if (picture.field.empty() && run.value().field("von Mises stress"))
            picture.field = "von Mises stress";
    }
    if (picture.field == "none") picture.field.clear();
    picture.part = text(inputs, "part");
    if (const auto view = text(inputs, "view"); !view.empty()) {
        const Json numbers = Json::parse("[" + view + "]", nullptr, false);
        picture.direction = numbers.is_array() ? numbers : Json(view);
    }
    if (const auto size = text(inputs, "size"); !size.empty()) {
        if (std::sscanf(size.c_str(), "%d x %d", &picture.size[0], &picture.size[1]) != 2 &&
            std::sscanf(size.c_str(), "%dx%d", &picture.size[0], &picture.size[1]) != 2) {
            return Problem{"E-INPUT", std::format("The size {} is not clear", size),
                           "Write it as 1600 x 1000"};
        }
    }
    picture.dark = text(inputs, "background") == "dark";
    if (const auto colours = text(inputs, "colours"); !colours.empty()) picture.colours = colours;
    if (inputs.contains("smallest") != inputs.contains("largest")) {
        return Problem{"E-INPUT", "Only one end of the colours was given",
                       "Give the smallest and the largest value"};
    }
    if (inputs.contains("smallest")) {
        picture.limits = {inputs.at("smallest").get<double>(), inputs.at("largest").get<double>()};
    }
    picture.moved = inputs.value("moved", 1.0);
    if (const auto time = text(inputs, "time"); !time.empty()) {
        const auto moment = units::parse_quantity(time, units::kTime);
        if (!moment) return moment.problem();
        picture.time_s = moment.value().si;
    }
    picture.state = text(inputs, "state");
    picture.display = inputs.value("display", Json::object());
    picture.view = inputs.value("camera", Json::object());
    return paraview::save_picture(picture, progress);
}

/// Values along a line through the part, or, without a line, how many places have which value.
Outcome<Result> plot(Session& session, const Json& inputs, Progress&) {
    const auto target = text(inputs, "target");
    if (const auto stop = would_replace(inputs, target)) return *stop;
    const auto run = run_in(session, inputs);
    if (!run) return run.problem();
    const auto numbers = numbers_of(run.value(), inputs);
    if (!numbers) return numbers.problem();
    const auto& [info, values] = numbers.value();
    const auto count = static_cast<std::size_t>(std::clamp(inputs.value("count", 50L), 2L, 1000L));
    Json x = Json::array(), y = Json::array();
    Json across, up;
    if (inputs.contains("from") != inputs.contains("to")) {
        return Problem{"E-INPUT", "A line needs two ends", "Give from and to, or neither"};
    }
    if (inputs.contains("from")) {
        const auto from = point_in(inputs, "from"), to = point_in(inputs, "to");
        if (!from) return from.problem();
        if (!to) return to.problem();
        for (const auto& one :
             results::along_line(run.value(), numbers.value(), from.value(), to.value(), count)) {
            x.push_back(one.distance_m);
            y.push_back(one.values ? Json(one.values->front()) : Json());
        }
        if (std::ranges::all_of(y, [](const Json& one) { return one.is_null(); })) {
            return Problem{"E-INPUT", "The line does not go through the part", "Move its ends"};
        }
        across = {{"name", "distance"}, {"unit", "m"}};
        up = {{"name", info.name}, {"unit", info.unit}};
    } else {
        const auto [low, high] = std::ranges::minmax(values);
        std::vector<long> found(count, 0);
        for (const double value : values) {
            const double share = high > low ? (value - low) / (high - low) : 0.0;
            ++found[std::min(static_cast<std::size_t>(share * static_cast<double>(count)), count - 1)];
        }
        for (std::size_t i = 0; i < count; ++i) {
            x.push_back(low + (high - low) * (static_cast<double>(i) + 0.5) / static_cast<double>(count));
            y.push_back(found[i]);
        }
        across = {{"name", info.name}, {"unit", info.unit}};
        up = {{"name", info.on_points ? "number of points" : "number of elements"}, {"unit", ""}};
    }
    across["values"] = x;
    up["values"] = y;
    Json answer{{"run", run.value().id()}, {"x", across}, {"y", Json::array({up})}};
    if (!target.empty()) {
        const auto head = [](const Json& axis) {
            const auto unit = axis["unit"].get<std::string>();
            return axis["name"].get<std::string>() + (unit.empty() ? "" : " (" + unit + ")");
        };
        std::string table = std::format("# run {}\n{},{}\n", run.value().id(), head(across), head(up));
        for (std::size_t i = 0; i < x.size(); ++i) {
            table += x[i].dump() + "," + (y[i].is_null() ? "" : y[i].dump()) + "\n";
        }
        if (const auto written = files::write_safely(target, table); !written) return written.problem();
        answer["files"] = Json::array({target});
    }
    return Result{.value = std::move(answer), .warnings = {}};
}

}  // namespace

void add_picture_commands() {
    const std::string group = "Results, sound, and pictures";
    add_command(
        {.name = "SavePicture",
         .group = group,
         .label = "Save picture",
         .help = "Draws a run, or any file that ParaView reads, and saves the picture.",
         .inputs = {kRun, needed("target", "path", "A new .png, .jpg, .tiff, or .bmp file"),
                    maybe("field", "text",
                          "Gives the colours. The von Mises stress if left out, none for the shape alone"),
                    kPart,
                    maybe("view", "text",
                          "front, back, left, right, above, below, corner, or a direction such as 1, 0, 0",
                          "front"),
                    maybe("size", "text", "In pixels", "1600 x 1000"),
                    maybe("background", "choice", "Behind the part", "light", {"light", "dark"}),
                    maybe("colours", "text", "viridis, inferno, grey, two sided, or a name from ParaView",
                          "viridis"),
                    maybe("smallest", "number", "Value of the first colour, in SI units"),
                    maybe("largest", "number", "Value of the last colour, in SI units"),
                    maybe("moved", "number", "Shows the movement this many times", 1.0),
                    maybe("time", "time", "The last moment if left out"),
                    maybe("state", "path", "Also keeps the scene for ParaView's own window, as .pvsm"),
                    maybe("display", "table", "Settings of ParaView's representation, under its own names"),
                    maybe("camera", "table", "Settings of ParaView's view, under its own names"), kYes},
         .needs_project = false,
         .is_long = true,
         .command_line = "matrix results RUN --picture FILE",
         .python = "run.picture(path, view)"},
        save_picture);
    add_command(
        {.name = "Plot",
         .group = group,
         .label = "Plot",
         .help = "Gives values along a line through the part, or how often each value is found.",
         .inputs = {kRun, kField, kPart, maybe("from", "table", "Three lengths, where the line starts"),
                    maybe("to", "table", "Three lengths, where it ends"),
                    maybe("count", "whole", "How many values, 1000 at most", 50),
                    maybe("target", "path", "A new .csv file"), kYes},
         .needs_project = false,
         .is_long = true,
         .command_line = "matrix plot RUN --value FIELD",
         .python = "run.plot(...)"},
        plot);
}

}  // namespace matrix
