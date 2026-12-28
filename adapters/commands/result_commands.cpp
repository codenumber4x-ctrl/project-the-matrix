#include <algorithm>
#include <format>

#include "adapters/commands/result_inputs.hpp"
#include "adapters/commands/tool_commands.hpp"
#include "adapters/paraview/filters.hpp"
#include "core/results/compare.hpp"
#include "core/units/quantity.hpp"

namespace matrix {
namespace {

namespace fs = std::filesystem;
using namespace inputs;
using results::Run;

/// A limit in the unit kind of the field, such as 5 MPa for a stress
Outcome<std::optional<double>> limit_in(const Json& inputs, const char* name, const std::string& unit) {
    const auto words = text(inputs, name);
    if (words.empty()) return std::optional<double>();
    units::Dimension dimension = units::kNone;
    if (!unit.empty()) {
        const auto known = units::parse_unit(unit);
        if (!known) return known.problem();
        dimension = known.value().dimension;
    }
    const auto quantity = units::parse_quantity(words, dimension);
    if (!quantity) return quantity.problem();
    return std::optional(quantity.value().si);
}

Json as_json(const results::Found& found, const results::FieldInfo& info) {
    return {{info.on_points ? "point" : "element", found.number},
            {"place_m", found.place},
            {"value", found.value}};
}

/// Of a stress, the size is not known here, so only fields with one or three numbers have a smallest and
/// largest.
Json overview(const Run& run, const results::FieldInfo& info, const std::string& part) {
    Json one{{"name", info.name},
             {"unit", info.unit},
             {"on", info.on_points ? "points" : "elements"},
             {"count", info.count},
             {"width", info.width}};
    const auto numbers = results::one_part(run.field(info.full_name()).value(), part);
    if (numbers) {
        one["smallest"] = as_json(extreme(run, numbers.value(), false), info);
        one["largest"] = as_json(extreme(run, numbers.value(), true), info);
    }
    return one;
}

Outcome<Result> read_result(Session& session, const Json& inputs, Progress& progress) {
    const auto target = text(inputs, "target"), name = text(inputs, "field");
    if (const auto stop = would_replace(inputs, target)) return *stop;
    const auto run = run_in(session, inputs);
    if (!run) return run.problem();
    const Run& one = run.value();
    if (!target.empty() && fs::path(target).extension() != ".csv") {
        return paraview::export_file(one.file().string(), target, Json::object(), progress);
    }
    Result result{.value = {{"run", one.id()}}, .warnings = {}};
    if (name.empty()) {
        if (!target.empty()) return Problem{"E-INPUT", "A table needs a field", "Give the field"};
        result.value.update({{"points", one.points().size()},
                             {"elements", one.elements().size()},
                             {"fields", Json::array()},
                             {"results", one.summary().value("results", Json::object())}});
        for (const auto& info : one.fields()) result.value["fields"].push_back(overview(one, info, ""));
        return result;
    }
    const auto field = one.field(name);
    if (!field) return field.problem();
    const auto& info = field.value().info;
    if (!target.empty()) {
        const auto written = results::write_csv(target, one, {field.value()});
        if (!written) return written.problem();
        result.value["files"] = Json::array({target});
        return result;
    }
    if (const auto part = text(inputs, "part"); !part.empty()) {
        if (const auto known = results::one_part(field.value(), part); !known) return known.problem();
    }
    result.value.update(overview(one, info, text(inputs, "part")));
    const auto number = inputs.find("number");
    if (inputs.contains("place")) {
        const auto place = point_in(inputs, "place");
        if (!place) return place.problem();
        const auto values = results::value_at(one, field.value(), place.value());
        if (!values) return values.problem();
        result.value["place_m"] = place.value();
        result.value["values"] = values.value();
    } else if (number != inputs.end() && number->is_number_integer()) {
        const auto row = number->get<long>();
        if (row < 0 || static_cast<std::size_t>(row) >= info.count) {
            return Problem{"E-NOTFOUND",
                           std::format("There is no {} {}", info.on_points ? "point" : "element", row),
                           std::format("They are numbered from 0 to {}", info.count - 1)};
        }
        const auto start = field.value().values.begin() + row * static_cast<long>(info.width);
        result.value["place_m"] = one.places(info.on_points)[static_cast<std::size_t>(row)];
        result.value["values"] = std::vector(start, start + static_cast<long>(info.width));
    }
    return result;
}

Outcome<Result> find_values(Session& session, const Json& inputs, Progress&) {
    const auto run = run_in(session, inputs);
    if (!run) return run.problem();
    const auto numbers = numbers_of(run.value(), inputs);
    if (!numbers) return numbers.problem();
    const auto& info = numbers.value().info;
    const auto above = limit_in(inputs, "above", info.unit), below = limit_in(inputs, "below", info.unit);
    if (!above) return above.problem();
    if (!below) return below.problem();
    const auto largest = inputs.value("largest", 10L);
    const auto found =
        results::find_values(run.value(), numbers.value(),
                             {.above = above.value(),
                              .below = below.value(),
                              .largest = static_cast<std::size_t>(std::clamp(largest, 1L, 1000L))});
    Json answer{{"run", run.value().id()}, {"field", info.name}, {"unit", info.unit},
                {"total", found.total},    {"of", info.count},   {"places", Json::array()}};
    for (const auto& one : found.places) answer["places"].push_back(as_json(one, info));
    return Result{.value = std::move(answer), .warnings = {}};
}

Outcome<Result> check_result(Session& session, const Json& inputs, Progress&) {
    const auto run = run_in(session, inputs);
    if (!run) return run.problem();
    return Result{.value = results::check_run(run.value()), .warnings = {}};
}

Outcome<Result> compare_runs(Session& session, const Json& inputs, Progress&) {
    const auto first = run_in(session, inputs), second = run_in(session, inputs, "other");
    if (!first) return first.problem();
    if (!second) return second.problem();
    const auto answer = results::compare_runs(first.value(), second.value());
    if (!answer) return answer.problem();
    return Result{.value = answer.value(), .warnings = {}};
}

/// The facts about a file. The window also draws it. Our own results need no ParaView for this.
Outcome<Result> view_file(Session& session, const Json& inputs, Progress& progress) {
    const auto file = text(inputs, "file");
    if (!fs::exists(file))
        return Problem{"E-NOTFOUND", std::format("There is no file {}", file), "Check the name"};
    if (fs::is_directory(file) || Run::open(file)) return read_result(session, {{"run", file}}, progress);
    return paraview::look(file, progress);
}

}  // namespace

void add_result_commands() {
    const std::string group = "Results, sound, and pictures";
    add_command(
        {.name = "ReadResult",
         .group = group,
         .label = "Results",
         .help = "Lists the fields of a run, reads one, or writes them to a file.",
         .inputs = {kRun, maybe("field", "text", "All of them if left out"), kPart,
                    maybe("place", "table", "Three lengths. Gives the value there, between the points"),
                    maybe("number", "whole", "Of a point or element, from 0. Gives its value"),
                    maybe("target", "path",
                          "A new file. A .csv holds one field with units. For other endings "
                          "ParaView writes all fields"),
                    kYes},
         .needs_project = false,
         .is_long = true,
         .command_line = "matrix results RUN",
         .python = "run.field(name)"},
        read_result);
    add_command({.name = "FindValues",
                 .group = group,
                 .label = "Find by value",
                 .help = "Finds the places with the largest values, or with values beyond a limit.",
                 .inputs = {kRun, kField, kPart, maybe("above", "text", "With a unit, such as 5 MPa"),
                            maybe("below", "text", "With a unit, such as 5 MPa"),
                            maybe("largest", "whole", "How many places to list, 1000 at most", 10)},
                 .needs_project = false,
                 .is_long = true,
                 .command_line = "matrix results RUN --find FIELD --largest 10",
                 .python = "run.find(name, ...)"},
                find_values);
    add_command({.name = "CheckResult",
                 .group = group,
                 .label = "Check result",
                 .help = "Checks the balance of forces, the volume, the numbers, and the files of a run.",
                 .inputs = {kRun},
                 .needs_project = false,
                 .is_long = true,
                 .command_line = "matrix results RUN --checks",
                 .python = "run.checks()"},
                check_result);
    add_command({.name = "CompareRuns",
                 .group = group,
                 .label = "Compare",
                 .help = "Shows what differs between two runs: settings, versions, and results.",
                 .inputs = {kRun, needed("other", "item", "The run to compare with, or its folder")},
                 .needs_project = false,
                 .is_long = true,
                 .command_line = "matrix compare RUN OTHER",
                 .python = "run.compare(other)"},
                compare_runs);
    add_command({.name = "ViewFile",
                 .group = "One file, no project",
                 .label = "Open file",
                 .help = "Says what a file holds. The window also shows it.",
                 .inputs = {needed("file", "path", "Any file that ParaView reads")},
                 .needs_project = false,
                 .is_long = true,
                 .command_line = "matrix view FILE",
                 .python = "mx.show(file)"},
                view_file);
    add_picture_commands();
}

}  // namespace matrix
