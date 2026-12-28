#include "adapters/commands/inputs.hpp"

#include <algorithm>
#include <format>
#include <thread>

#include "core/settings/settings.hpp"

namespace matrix::commands {

std::string text_of(const Json& inputs, const std::string& name) {
    const auto found = inputs.find(name);
    return found == inputs.end() || !found->is_string() ? "" : found->get<std::string>();
}

std::vector<std::string> list_of(const Json& inputs, const std::string& name) {
    const auto found = inputs.find(name);
    std::vector<std::string> list;
    if (found == inputs.end()) return list;
    if (found->is_string() && !found->get<std::string>().empty()) list.push_back(*found);
    if (found->is_array()) {
        for (const auto& entry : *found) {
            if (entry.is_string()) list.push_back(entry);
        }
    }
    return list;
}

Outcome<double> above_zero(const Json& inputs, const std::string& name, const units::Dimension& dimension) {
    const auto text = text_of(inputs, name);
    if (text.empty()) return 0.0;
    const auto value = units::parse_quantity(text, dimension);
    if (!value) return value.problem();
    if (value.value().si > 0.0) return value.value().si;
    return Problem{"E-INPUT", std::format("{} is {}", name, text), "Give a value above 0, or leave it out"};
}

Outcome<std::optional<units::Unit>> unit_in(const Json& inputs, const std::string& name) {
    const auto text = text_of(inputs, name);
    if (text.empty()) return std::optional<units::Unit>();
    const auto unit = units::parse_unit(text);
    if (!unit) return unit.problem();
    return std::optional(unit.value());
}

InputInfo units_input() {
    return {
        .name = "units",
        .kind = "text",
        .help =
            "Unit of the numbers in the file: mm, cm, m, or inch. Only needed if the file does not say it",
        .required = false,
        .choices = {}};
}

std::vector<InputInfo> format_inputs(const std::string& unit_name) {
    return {{unit_name, "text", "Unit of the numbers in the new file. Standard: m", false, nullptr, {}},
            {"version", "choice", "Only for Gmsh files. Standard: 2.2", false, nullptr, {"2.2", "4.1"}},
            {"fineness",
             "length",
             "CAD: how far triangles may be from the true face. Standard: 1/2000 of the size",
             false,
             nullptr,
             {}}};
}

std::vector<InputInfo> mesh_inputs() {
    const auto input = [](std::string name, std::string kind, std::string help, Json standard = nullptr) {
        return InputInfo{std::move(name), std::move(kind), std::move(help), false, std::move(standard), {}};
    };
    std::vector<InputInfo> list{
        input("size", "length", "Wanted length of element edges. Standard: 1/20 of the shape's diagonal"),
        input("max_change", "length", "How far the skin may move. Standard: 1/1000 of the diagonal"),
        input("mesher", "choice", "The program that makes the mesh. Standard: as in your settings"),
        input("options", "table", "Settings of the mesher itself, by its own names"),
        input("cores", "whole", "Processor cores to use. Several parts are meshed side by side"),
        input("limit", "time", "Longest time for one part", "10 min"),
    };
    for (const auto& mesher : geometry::meshers()) list[2].choices.push_back(mesher.name);
    return list;
}

Outcome<geometry::MesherInfo> wanted_mesher(const Json& inputs) {
    const auto given = text_of(inputs, "mesher");
    const std::string usual = settings::value_of("mesh.mesher");
    return geometry::find_mesher(given.empty() && usual != "automatic" ? usual : given);
}

Outcome<geometry::MeshOptions> mesh_options(const Json& inputs, const Progress& progress) {
    geometry::MeshOptions options;
    options.stop = &progress.stop;
    for (const auto& [name, dimension, target] :
         {std::tuple("size", units::kLength, &options.size_m),
          std::tuple("max_change", units::kLength, &options.max_change_m),
          std::tuple("limit", units::kTime, &options.limit_s)}) {
        const auto value = above_zero(inputs, name, dimension);
        if (!value) return value.problem();
        if (value.value() > 0.0) *target = value.value();
    }
    if (const auto cores = inputs.find("cores"); cores != inputs.end() && !cores->is_null()) {
        if (!cores->is_number_integer() || cores->get<long long>() < 1) {
            return Problem{"E-INPUT", std::format("cores is {}", cores->dump()), "Give 1 or more"};
        }
        const long long most = std::max(1U, std::thread::hardware_concurrency());
        options.cores = static_cast<int>(std::min(cores->get<long long>(), most));
    }
    if (const auto own = inputs.find("options"); own != inputs.end() && !own->is_null()) {
        if (!own->is_object())
            return Problem{"E-INPUT", "options is not a table", "Give names with their values"};
        for (const auto& [name, value] : own->items()) {
            options.own[name] = value.is_string() ? value.get<std::string>() : value.dump();
        }
    }
    return options;
}

std::vector<InputInfo> repair_inputs() {
    const auto input = [](std::string name, std::string help) {
        return InputInfo{std::move(name), "length", std::move(help), false, nullptr, {}};
    };
    return {
        input("join", "Points closer than this become one. Standard: 1/1,000,000 of the size"),
        input("largest_hole", "Holes up to this width are filled. Standard: 1/20 of the size"),
        input("smallest_piece", "Loose pieces below this size are removed. Standard: 1/100 of the size"),
        input("max_change", "A repair that moves the surface more is refused. Standard: 1/1000 of the size"),
    };
}

Outcome<geometry::RepairOptions> repair_options(const Json& inputs) {
    geometry::RepairOptions options;
    for (const auto& [name, target] :
         {std::pair("join", &options.join_m), std::pair("largest_hole", &options.largest_hole_m),
          std::pair("smallest_piece", &options.smallest_piece_m),
          std::pair("max_change", &options.max_move_m)}) {
        const auto value = above_zero(inputs, name, units::kLength);
        if (!value) return value.problem();
        *target = value.value();
    }
    return options;
}

Json rows(const std::vector<Problem>& problems) {
    Json list = Json::array();
    for (const auto& p : problems) list.push_back({{"code", p.code}, {"text", p.text}, {"fix", p.fix}});
    return list;
}

Json facts_of(const geometry::SurfaceReport& report) {
    return {{"pieces", report.pieces},
            {"closed", report.closed()},
            {"volume_m3", report.volume_m3},
            {"area_m2", report.area_m2},
            {"low_m", std::array<double, 3>(report.low)},
            {"high_m", std::array<double, 3>(report.high)}};
}

Json facts_of(const geometry::FileCheck& check) {
    Json facts{{"format", check.format},
               {"unit", check.unit},
               {"kind", check.is_mesh ? "mesh" : "surface"},
               {"points", check.points},
               {"triangles", check.triangles},
               {"elements", check.elements},
               {"bodies", check.bodies},
               {"regions", check.regions}};
    facts.update(facts_of(check.surface));
    if (check.is_mesh) {
        facts["volume_m3"] = check.quality.volume_m3;
        facts["worst_shape"] = check.quality.worst_shape;
        facts["worst_element"] = check.quality.worst + 1;  // people count from 1
        facts["inverted"] = check.quality.inverted.size();
    }
    facts["problems"] = rows(check.problems);
    return facts;
}

Json facts_of(const geometry::MeshedShape& made) {
    return {{"points", made.mesh.points.size()},
            {"elements", made.mesh.tets.size()},
            {"inverted", made.quality.inverted.size()},
            {"worst_shape", made.quality.worst_shape},
            {"worst_element", made.quality.worst + 1},
            {"volume_m3", made.quality.volume_m3},
            {"volume_change", made.change.volume_change},
            {"volume_doubt", made.before.volume_doubt},
            {"largest_move_m", made.change.largest_move_m},
            {"size_m", made.used.size_m},
            {"max_change_m", made.used.max_change_m},
            {"options", made.used.own},
            {"tries", made.tries}};
}

Json facts_of(const geometry::RepairReport& report) {
    Json steps = Json::array();
    for (const auto& step : report.steps) {
        steps.push_back({{"what", step.what}, {"count", step.count}, {"detail", step.detail}});
    }
    return {{"changes", steps},
            {"largest_move_m", report.change.largest_move_m},
            {"volume_change", report.change.volume_change},
            {"before", facts_of(report.before)},
            {"after", facts_of(report.after)},
            {"left", rows(report.left)},
            {"join_m", report.used.join_m},
            {"largest_hole_m", report.used.largest_hole_m},
            {"smallest_piece_m", report.used.smallest_piece_m},
            {"max_change_m", report.used.max_move_m}};
}

Json facts_of(const geometry::ExportReport& report) {
    return {{"file", report.file.string()}, {"format", report.format},       {"unit", report.unit},
            {"points", report.points},      {"triangles", report.triangles}, {"elements", report.elements},
            {"lost", rows(report.lost)}};
}

void tell(const Progress& progress, double share, const std::string& text) {
    if (progress.tell) progress.tell(share, text);
}

}  // namespace matrix::commands
