#include "adapters/commands/part_commands.hpp"

#include <algorithm>
#include <format>
#include <thread>

#include "adapters/commands/import_parts.hpp"
#include "core/geometry/formats/formats.hpp"
#include "core/geometry/formats/table.hpp"
#include "core/geometry/import/unit.hpp"

namespace matrix {
namespace {

using namespace commands;
namespace fs = std::filesystem;

Outcome<Result> repair_parts(Session& session, const Json& inputs, Progress& progress) {
    const auto options = repair_options(inputs);
    if (!options) return options.problem();
    const auto parts = chosen_parts(session, inputs, "parts");
    if (!parts) return parts.problem();
    const auto metre = units::parse_unit("m");
    Result result{{{"parts", Json::array()}, {"failed", Json::array()}}, {}};
    for (std::size_t i = 0; i < parts.value().size(); ++i) {
        if (progress.stop)
            return Problem{"E-TOOL", "The repair was stopped", "The project is unchanged. Repair again"};
        auto part = parts.value()[i];
        tell(progress, static_cast<double>(i) / static_cast<double>(parts.value().size()), part.name);
        const auto imported = read_item(session.folder(), part);
        auto repaired = imported ? geometry::repair_shape(geometry::joined(imported.value()), options.value())
                                 : Outcome<geometry::Repaired>(imported.problem());
        if (!repaired) {
            const auto& problem = repaired.problem();
            if (parts.value().size() == 1) return problem;
            result.value["failed"].push_back(
                {{"item", part.id}, {"code", problem.code}, {"text", problem.text}, {"fix", problem.fix}});
            result.warnings.push_back({problem.code, part.name + ": " + problem.text, problem.fix});
            continue;
        }
        auto& [surface, report] = repaired.value();
        auto facts = facts_of(report);
        facts["item"] = part.id;
        facts["changed"] = !report.steps.empty();
        for (const auto& left : report.left) {
            result.warnings.push_back({left.code, part.name + ": " + left.text, left.fix});
        }
        if (!report.steps.empty()) {
            const auto kept = keep(session.folder(), file_name(part.name) + "-repaired.ply",
                                   geometry::formats::write_ply(surface, geometry::unit_note(metre.value())));
            if (!kept) return kept.problem();
            part.file = kept.value().file;
            part.settings["fingerprint"] = kept.value().fingerprint;
            part.settings["units"] = "m";
            part.settings["repair"] = facts;
            geometry::Imported now{.format = "PLY", .unit = "m", .parts = {}, .warnings = {}};
            now.parts.push_back({.name = part.name, .surface = std::move(surface)});
            describe(part, geometry::check_imported(now));
            if (const auto put = session.put(part); !put) return put.problem();
            if (const auto marked = mark_meshes(session, part.id, "The shape was repaired"); !marked)
                return marked;
        }
        result.value["parts"].push_back(std::move(facts));
    }
    if (result.value["parts"].empty()) return result.warnings.front();
    return result;
}

Outcome<Result> export_item(Session& session, const Json& inputs, Progress& progress) {
    const auto unit = unit_in(inputs, "units");
    if (!unit) return unit.problem();
    auto item = session.find(text_of(inputs, "item"));
    if (!item) return item.problem();
    if (item.value().kind != "part" && item.value().kind != "mesh") {
        return Problem{"E-EXPORT", std::format("A {} cannot be written this way", item.value().kind),
                       "Choose a part or a mesh. Files of a run are in its folder"};
    }
    const fs::path target = text_of(inputs, "target");
    if (!geometry::check_target(target, item.value().kind == "mesh") && item.value().kind == "part") {
        // A format for solids gets the mesh of the part, if there is one.
        for (const auto& other : session.items()) {
            if (other.kind == "mesh" && other.parent == item.value().id && other.state != "out_of_date")
                item = other;
        }
    }
    const auto folder = fs::weakly_canonical(session.folder() / "geometry");
    if (fs::weakly_canonical(target).parent_path() == folder) {
        return Problem{"E-INPUT", "The folder geometry/ holds originals", "Choose a place outside of it"};
    }
    tell(progress, -1.0, "Writing " + target.filename().string());
    const auto imported = read_item(session.folder(), item.value());
    if (!imported) return imported.problem();
    const geometry::ExportOptions options{.unit = unit.value(), .version = text_of(inputs, "version")};
    const auto report = geometry::export_file(imported.value(), target, options);
    if (!report) return report.problem();
    auto facts = facts_of(report.value());
    facts["item"] = item.value().id;
    if (const auto licence = text_of(item.value().settings, "licence"); !licence.empty())
        facts["licence"] = licence;
    return Result{facts, report.value().lost};
}

CommandInfo command(std::string name, std::string label, std::string help, std::string command_line,
                    std::string python, std::vector<InputInfo> inputs) {
    return {.name = std::move(name),
            .group = "Shapes, robots, and environments",
            .label = std::move(label),
            .help = std::move(help),
            .inputs = std::move(inputs),
            .changes_project = true,
            .is_long = true,
            .command_line = std::move(command_line),
            .python = std::move(python)};
}

}  // namespace

void add_part_commands() {
    const auto input = [](std::string name, std::string kind, std::string help, bool required = false) {
        return InputInfo{std::move(name), std::move(kind), std::move(help), required, nullptr, {}};
    };
    auto kind = input("kind", "choice", "What the part is");
    kind.choices = {"bone", "muscle", "other"};
    add_command(
        command("ImportFile", "Import",
                "Copies shapes or meshes into the project. Give a file, several, or a folder.",
                "matrix import FILE --units mm --kind bone", "project.import_file(path, units=\"mm\")",
                {input("path", "paths", "A file, a list of files, or a folder", true), units_input(), kind,
                 input("name", "text", "Name of the part. Standard: from the file"),
                 input("fineness", "length",
                       "CAD: how far triangles may be from the true face. Standard: 1/2000 of the size")}),
        import_parts);
    add_command(command("RefreshFile", "Refresh from file",
                        "Reads the original file of a part again, if it has changed.", "matrix refresh ITEM",
                        "part.refresh()", {input("item", "item", "The part", true)}),
                refresh_part);
    auto repair = command(
        "RepairGeometry", "Repair geometry",
        "Joins points, removes broken triangles and specks, turns faces outwards, and fills small holes.",
        "matrix repair PART --max-change 1mm", "part.repair(max_change=\"1 mm\")", repair_inputs());
    repair.group = "Repair and mesh";
    repair.inputs.insert(repair.inputs.begin(),
                         input("parts", "items", "Parts to repair. Standard: all of them"));
    add_command(repair, repair_parts);

    auto write = command("ExportItem", "Export", "Writes a part or a mesh to a file of another format.",
                         "matrix export ITEM FILE", "project.export_file(item, path)",
                         {input("item", "item", "A part or a mesh", true),
                          input("target", "path", "The new file. Its ending chooses the format", true)});
    write.changes_project = false;
    for (const auto& more : format_inputs("units")) {
        if (more.name != "fineness") write.inputs.push_back(more);
    }
    add_command(write, export_item);
}

}  // namespace matrix
