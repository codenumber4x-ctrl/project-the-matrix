#include "adapters/commands/file_commands.hpp"

#include <mutex>

#include "adapters/commands/inputs.hpp"
#include "adapters/commands/mesh_commands.hpp"
#include "adapters/commands/part_commands.hpp"
#include "adapters/febio/study.hpp"
#include "adapters/ftetwild/run.hpp"
#include "adapters/opencascade/client.hpp"

namespace matrix {
namespace commands {
namespace {

constexpr auto kGroup = "One file, no project";

InputInfo path_input(std::string name, std::string help) {
    return {.name = std::move(name), .kind = "path", .help = std::move(help), .choices = {}};
}

std::vector<InputInfo> joined(std::vector<InputInfo> first, const std::vector<InputInfo>& more) {
    first.insert(first.end(), more.begin(), more.end());
    return first;
}

}  // namespace

void add_file_tools() {
    static std::once_flag done;
    std::call_once(done, [] {
        geometry::set_cad_tool(opencascade::cad_tool());
        geometry::add_mesher(ftetwild::info());              // another mesher needs one more line here
        engine::add_solver("febio", febio::study_solver());  // and another solver here
    });
}

Outcome<Result> check_file(const Json& inputs) {
    const auto unit = unit_in(inputs, "units");
    if (!unit) return unit.problem();
    const auto check = geometry::check_file(text_of(inputs, "source"), unit.value());
    if (!check) return check.problem();
    return Result{facts_of(check.value()), check.value().warnings};
}

Outcome<Result> mesh_file(const Json& inputs, Progress& progress) {
    const auto unit = unit_in(inputs, "units");
    if (!unit) return unit.problem();
    const auto options = mesh_options(inputs, progress);
    if (!options) return options.problem();
    const auto mesher = geometry::find_mesher(text_of(inputs, "mesher"));
    if (!mesher) return mesher.problem();
    tell(progress, -1.0, mesher.value().label + " is meshing");
    const auto target = text_of(inputs, "target");
    const auto made = geometry::mesh_file(text_of(inputs, "source"), target, unit.value(), options.value(),
                                          mesher.value().mesh);
    if (!made) return made.problem();
    auto facts = facts_of(made.value());
    facts["file"] = target;
    facts["mesher"] = mesher.value().name;
    return Result{facts, geometry::warnings_of(made.value())};
}

Outcome<Result> repair_file(const Json& inputs) {
    const auto unit = unit_in(inputs, "units");
    if (!unit) return unit.problem();
    const auto options = repair_options(inputs);
    if (!options) return options.problem();
    const auto target = text_of(inputs, "target");
    const auto report =
        geometry::repair_file(text_of(inputs, "source"), target, unit.value(), options.value());
    if (!report) return report.problem();
    auto facts = facts_of(report.value());
    facts["file"] = target;
    return Result{facts, report.value().left};
}

Outcome<Result> convert_file(const Json& inputs) {
    const auto unit = unit_in(inputs, "units"), to = unit_in(inputs, "to_units");
    if (!unit) return unit.problem();
    if (!to) return to.problem();
    const auto fineness = above_zero(inputs, "fineness", units::kLength);
    if (!fineness) return fineness.problem();
    const auto report = geometry::convert_file(text_of(inputs, "source"), text_of(inputs, "target"),
                                               {.unit = unit.value(), .fineness_m = fineness.value()},
                                               {.unit = to.value(), .version = text_of(inputs, "version")});
    if (!report) return report.problem();
    return Result{facts_of(report.value()), report.value().lost};
}

}  // namespace commands

void add_file_commands() {
    using namespace commands;
    add_file_tools();
    const auto source = path_input("source", "The file to read. It is never changed");
    const auto add = [](CommandInfo info, Outcome<Result> (*work)(const Json&)) {
        info.group = kGroup;
        info.needs_project = false;
        add_command(std::move(info),
                    [work](Session&, const Json& inputs, Progress&) { return work(inputs); });
    };
    CommandInfo check{.name = "CheckFile",
                      .group = "",
                      .label = "Check a file",
                      .help = "",
                      .inputs = {},
                      .command_line = "",
                      .python = ""};
    check.help = "Says what a shape or mesh holds, and what is wrong with it.";
    check.inputs = {source, units_input()};
    check.command_line = "matrix check FILE --units mm";
    check.python = "mx.check(source, unit=\"mm\")";
    add(check, check_file);

    CommandInfo repair = check;
    repair.name = "RepairFile";
    repair.label = "Repair a file";
    repair.help =
        "Joins points, removes broken triangles and specks, turns faces outwards, and fills small holes.";
    repair.inputs =
        joined({source, path_input("target", "The repaired shape"), units_input()}, repair_inputs());
    repair.is_long = true;
    repair.command_line = "matrix repair SOURCE -o TARGET";
    repair.python = "mx.repair(source, target)";
    add(repair, repair_file);

    CommandInfo convert = check;
    convert.name = "ConvertFile";
    convert.label = "Convert a file";
    convert.help = "Changes a shape or mesh into another format, and says what that format cannot hold.";
    convert.inputs =
        joined({source, path_input("target", "The new file. Its ending chooses the format"), units_input()},
               format_inputs("to_units"));
    convert.is_long = true;
    convert.command_line = "matrix convert SOURCE TARGET";
    convert.python = "mx.convert(source, target)";
    add(convert, convert_file);

    CommandInfo mesh = check;
    mesh.name = "MeshFile";
    mesh.group = kGroup;
    mesh.label = "Mesh a file";
    mesh.help = "Fills a shape with elements, and saves the mesh.";
    mesh.inputs =
        joined({source, path_input("target", "The mesh. Its ending chooses the format"), units_input()},
               mesh_inputs());
    mesh.needs_project = false;
    mesh.is_long = true;
    mesh.command_line = "matrix mesh SOURCE -o TARGET --size 2mm";
    mesh.python = "mx.mesh(source, target, size=\"2 mm\")";
    add_command(mesh,
                [](Session&, const Json& inputs, Progress& progress) { return mesh_file(inputs, progress); });

    add_part_commands();
    add_mesh_commands();
}

}  // namespace matrix
