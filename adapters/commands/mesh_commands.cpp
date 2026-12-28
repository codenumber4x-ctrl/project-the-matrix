#include "adapters/commands/mesh_commands.hpp"

#include <algorithm>
#include <format>
#include <mutex>

#include "adapters/commands/fibre_file.hpp"
#include "adapters/commands/part_files.hpp"
#include "adapters/commands/region_commands.hpp"
#include "core/files/fingerprint.hpp"

namespace matrix {
namespace {

using namespace commands;
namespace fs = std::filesystem;

/// One shape to mesh. `shape` is a part, or a mesh whose skin is meshed again.
struct Job {
    Item shape;
    Item mesh;  ///< filled in when it is done. Without an ID if it is new
    std::vector<Problem> warnings;
    std::optional<Problem> problem;
    bool from_cache = false;
};

/// Settings in a fixed order, so that the same wishes find the same stored mesh.
std::string settings_text(const std::string& mesher, const geometry::MeshOptions& options) {
    Json text{{"mesher", mesher},
              {"size_m", options.size_m},
              {"max_change_m", options.max_change_m},
              {"options", options.own}};
    return text.dump();
}

/// False for a stored mesh of an earlier version that would be refused today.
bool is_close(const Json& facts) {
    return !geometry::find_strays({facts.value("largest_move_m", 0.0), facts.value("volume_change", 0.0)},
                                  facts.value("max_change_m", 0.0), facts.value("volume_doubt", 0.0),
                                  facts.value("size_m", 0.0));
}

/// Meshes one shape, or takes the stored mesh. Runs beside others, and does not touch the session.
void run_job(Job& job, const fs::path& folder, const geometry::MesherInfo& mesher,
             const geometry::MeshOptions& options, bool again) {
    const auto shape = files::fingerprint(folder / job.shape.file);
    if (!shape) return void(job.problem = shape.problem());
    const auto file =
        geometry::place_in_cache(fs::path("cache"), {shape.value(), settings_text(mesher.name, options)});
    auto facts_file = folder / file;
    facts_file.replace_extension(".json");  // what is known about the mesh, beside it
    Json stored;
    if (const auto text = files::read_all(facts_file); text && fs::exists(folder / file)) {
        stored = Json::parse(text.value(), nullptr, false);
    }
    job.mesh.file = file.generic_string();
    job.mesh.settings = {{"mesher", mesher.name}, {"units", "m"}, {"shape_fingerprint", shape.value()}};
    // A stored mesh that somebody changed is made again.
    const auto known = files::fingerprint(folder / file);
    if (!again && known && stored.is_object() && stored.contains("warnings") &&
        text_of(stored.value("facts", Json::object()), "fingerprint") == known.value() &&
        is_close(stored["facts"])) {
        for (const auto& w : stored["warnings"]) {
            job.warnings.push_back({text_of(w, "code"), text_of(w, "text"), text_of(w, "fix")});
        }
        describe_mesh(job.mesh, stored["facts"], job.warnings);
        job.from_cache = true;
        return;
    }
    const auto imported = read_item(folder, job.shape);
    if (!imported) return void(job.problem = imported.problem());
    const auto made = geometry::make_mesh(geometry::joined(imported.value()), options, mesher.mesh);
    if (!made) return void(job.problem = made.problem());
    std::error_code error;
    fs::create_directories((folder / file).parent_path(), error);
    job.warnings = geometry::warnings_of(made.value());
    auto facts = facts_of(made.value());
    if (const auto written = geometry::write_vtu(folder / file, made.value().mesh, {}); !written) {
        return void(job.problem = written.problem());
    }
    if (const auto now = files::fingerprint(folder / file)) facts["fingerprint"] = now.value();
    const Json beside{{"facts", facts}, {"warnings", rows(job.warnings)}};
    if (const auto written = files::write_safely(facts_file, beside.dump(1)); !written) {
        return void(job.problem = written.problem());
    }
    describe_mesh(job.mesh, facts, job.warnings);
}

Outcome<Result> run_jobs(Session& session, std::vector<Job> jobs, const Json& inputs, Progress& progress) {
    const auto wishes = mesh_options(inputs, progress);
    if (!wishes) return wishes.problem();
    const auto mesher = wanted_mesher(inputs);
    if (!mesher) return mesher.problem();
    const auto given = inputs.find("again");
    const bool again = given != inputs.end() && given->is_boolean() && given->get<bool>();
    // Side by side is faster than several cores for one part, so cores are shared out over the parts.
    auto options = wishes.value();
    const int workers = std::clamp<int>(static_cast<int>(jobs.size()), 1, options.cores);
    options.cores = std::max(1, options.cores / workers);

    std::mutex one_at_a_time;
    std::size_t done = 0;
    const auto folder = session.folder();
    const auto report = [&](const std::string& text) {
        tell(progress, static_cast<double>(done) / static_cast<double>(jobs.size()), text);
    };
    report(std::format("{} is meshing {} shapes", mesher.value().label, jobs.size()));
    side_by_side(jobs.size(), workers, progress.stop, [&](std::size_t i) {
        run_job(jobs[i], folder, mesher.value(), options, again);
        const std::lock_guard lock(one_at_a_time);
        ++done;
        report(std::format("{} of {}: {}{}", done, jobs.size(), jobs[i].shape.name,
                           jobs[i].problem ? ", failed" : ""));
    });
    if (progress.stop) {
        return Problem{"E-TOOL", "Meshing was stopped",
                       "Finished meshes are stored. Start again to go on from there"};
    }
    Result result{{{"meshes", Json::array()}, {"failed", Json::array()}}, {}};
    for (auto& job : jobs) {
        if (job.problem) {
            if (jobs.size() == 1) return *job.problem;
            result.value["failed"].push_back({{"item", job.shape.id},
                                              {"code", job.problem->code},
                                              {"text", job.problem->text},
                                              {"fix", job.problem->fix}});
            result.warnings.push_back(
                {job.problem->code, job.shape.name + ": " + job.problem->text, job.problem->fix});
            continue;
        }
        if (job.mesh.id.empty()) job.mesh.id = session.new_id("mesh");
        if (const auto put = session.put(job.mesh); !put) return put.problem();
        for (const auto& w : job.warnings)
            result.warnings.push_back({w.code, job.shape.name + ": " + w.text, w.fix});
        for (auto& lost : lost_regions(session, job.mesh)) result.warnings.push_back(std::move(lost));
        result.value["meshes"].push_back({{"item", job.mesh.id},
                                          {"part", job.mesh.parent},
                                          {"elements", job.mesh.settings["elements"]},
                                          {"from_cache", job.from_cache}});
    }
    if (result.value["meshes"].empty()) return result.warnings.front();
    return result;
}

/// The mesh that was made for a part before keeps its ID, so studies still find it.
Item mesh_for(const std::vector<Item>& items, const Item& part) {
    for (const auto& item : items) {
        if (item.kind == "mesh" && item.parent == part.id && text_of(item.settings, "mesher") != "imported")
            return item;
    }
    Item mesh;
    mesh.kind = "mesh";
    mesh.name = part.name + " mesh";
    mesh.parent = part.id;
    return mesh;
}

Outcome<Result> generate_mesh(Session& session, const Json& inputs, Progress& progress) {
    const auto parts = chosen_parts(session, inputs, "parts");
    if (!parts) return parts.problem();
    const auto items = session.items();
    std::vector<Job> jobs;
    for (const auto& part : parts.value())
        jobs.push_back({.shape = part,
                        .mesh = mesh_for(items, part),
                        .warnings = {},
                        .problem = {},
                        .from_cache = false});
    return run_jobs(session, std::move(jobs), inputs, progress);
}

Outcome<Item> find_mesh(const Session& session, const std::string& name) {
    const auto item = session.find(name);
    if (!item) return item;
    if (item.value().kind == "mesh") return item;
    for (const auto& other : session.items()) {
        if (other.kind == "mesh" && other.parent == item.value().id && other.state != "out_of_date")
            return other;
    }
    return Problem{"E-NOTFOUND", std::format("{} has no mesh that fits its shape", item.value().name),
                   "Mesh it first"};
}

Outcome<Result> mesh_again(Session& session, const Json& inputs, Progress& progress) {
    const auto mesh = find_mesh(session, text_of(inputs, "mesh"));
    if (!mesh) return mesh.problem();
    const auto lost = mesh.value().settings.find("regions");
    const bool had_regions = lost != mesh.value().settings.end() && !lost->empty();
    Job job{.shape = mesh.value(), .mesh = mesh.value(), .warnings = {}, .problem = {}, .from_cache = false};
    auto result = run_jobs(session, {std::move(job)}, inputs, progress);
    if (result && had_regions) {
        result.value().warnings.push_back(
            {"E-MESH", "The new mesh does not have the regions of the old one", "Name them again, or undo"});
    }
    return result;
}

Outcome<Result> import_mesh(Session& session, const Json& inputs, Progress& progress) {
    const auto unit = unit_in(inputs, "units");
    if (!unit) return unit.problem();
    const auto part = session.find(text_of(inputs, "part"));
    if (!part) return part.problem();
    if (part.value().kind != "part")
        return Problem{"E-INPUT", part.value().name + " is not a part", "Choose a part"};
    const fs::path path = text_of(inputs, "path");
    tell(progress, -1.0, "Reading " + path.filename().string());
    const auto imported = geometry::import_file(path, {.unit = unit.value()});
    if (!imported) return imported.problem();
    if (!imported.value().parts.front().mesh) {
        return Problem{"E-READ", std::format("{} holds no solid elements", path.filename().string()),
                       "Import it as a shape, and mesh it"};
    }
    const auto check = geometry::check_imported(imported.value());
    const auto kept = keep_copy(session.folder(), path);
    if (!kept) return kept.problem();
    auto warnings = check.problems;
    const double volume = part.value().settings.value("volume_m3", 0.0);
    constexpr double most_apart = 0.1;
    if (volume > 0.0 && std::abs(check.quality.volume_m3 / volume - 1.0) > most_apart) {
        warnings.push_back({"E-MESH",
                            std::format("The mesh holds {:.4g} cm3, but {} holds {:.4g} cm3",
                                        1e6 * check.quality.volume_m3, part.value().name, 1e6 * volume),
                            "Check the unit, and that this is the right part"});
    }
    Item mesh;
    mesh.id = session.new_id("mesh");
    mesh.kind = "mesh";
    mesh.name = path.stem().string();
    mesh.parent = part.value().id;
    mesh.file = kept.value().file;
    mesh.settings = {{"mesher", "imported"},
                     {"units", imported.value().unit},
                     {"fingerprint", kept.value().fingerprint},
                     {"original", fs::absolute(path).lexically_normal().string()}};
    describe_mesh(mesh, facts_of(check), warnings);
    if (const auto put = session.put(mesh); !put) return put.problem();
    warnings.insert(warnings.end(), imported.value().warnings.begin(), imported.value().warnings.end());
    return Result{{{"item", mesh.id}, {"elements", check.elements}, {"regions", check.regions}}, warnings};
}

Outcome<Result> make_fibres(Session& session, const Json& inputs, Progress& progress) {
    auto mesh = find_mesh(session, text_of(inputs, "muscle"));
    if (!mesh) return mesh.problem();
    const auto imported = read_item(session.folder(), mesh.value());
    if (!imported) return imported.problem();
    if (!imported.value().parts.front().mesh)
        return Problem{"E-READ", "The mesh file holds no solid elements", "Mesh the part again"};
    tell(progress, -1.0, "Finding the fibre directions");
    const auto start = text_of(inputs, "start"), end = text_of(inputs, "end");
    const auto fibres = fibre_file(*imported.value().parts.front().mesh, start, end);
    if (!fibres) return fibres.problem();
    const auto key = files::fingerprint_of(mesh.value().file + "\n" + start + "\n" + end).substr(0, 20);
    const auto file = "cache/fibres/" + key + ".vtu";
    std::error_code error;
    fs::create_directories(session.folder() / "cache" / "fibres", error);
    if (const auto written = files::write_safely(session.folder() / file, fibres.value().vtu); !written) {
        return written.problem();
    }
    Json facts{{"file", file},
               {"start", start},
               {"end", end},
               {"elements", fibres.value().elements},
               {"mean_angle_rad", fibres.value().mean_angle_rad},
               {"largest_angle_rad", fibres.value().largest_angle_rad}};
    mesh.value().settings["fibres"] = facts;
    if (const auto put = session.put(mesh.value()); !put) return put.problem();
    facts["item"] = mesh.value().id;
    return Result{facts, {}};
}

}  // namespace

void add_mesh_commands() {
    const auto input = [](std::string name, std::string kind, std::string help, bool required = false) {
        return InputInfo{std::move(name), std::move(kind), std::move(help), required, nullptr, {}};
    };
    const auto add = [](std::string name, std::string label, std::string help, std::string command_line,
                        std::string python, std::vector<InputInfo> inputs, bool meshes, Handler handler) {
        if (meshes) {
            for (auto& more : mesh_inputs()) inputs.push_back(more);
        }
        add_command({.name = std::move(name),
                     .group = "Repair and mesh",
                     .label = std::move(label),
                     .help = std::move(help),
                     .inputs = std::move(inputs),
                     .changes_project = true,
                     .is_long = true,
                     .command_line = std::move(command_line),
                     .python = std::move(python)},
                    std::move(handler));
    };
    add("GenerateMesh", "Generate mesh",
        "Fills parts with elements. A stored mesh is used again if nothing changed.",
        "matrix mesh PART --size 2mm", "part.mesh(size=\"2 mm\")",
        {input("parts", "items", "Parts to mesh. Standard: all of them"),
         input("again", "flag", "Makes a new mesh even if one is stored")},
        true, generate_mesh);
    add("ImportMesh", "Import a mesh", "Adds a mesh that another program made to a part.",
        "matrix import MESH --part PART", "part.import_mesh(path)",
        {input("path", "path", "The mesh file", true), input("part", "item", "The part it belongs to", true),
         units_input()},
        false, import_mesh);
    add("MeshAgain", "Mesh again", "Meshes the skin of a mesh with other settings.",
        "matrix mesh PART --again", "mesh.again(size=\"1 mm\")",
        {input("mesh", "item", "The mesh, or its part", true)}, true, mesh_again);
    add("MakeFibres", "Fibre directions",
        "Finds the directions in which a muscle pulls, from one end to the other.",
        "matrix fibres MUSCLE --start 0:0.25 --end 0.72:1", "muscle.make_fibres(start, end)",
        {input("muscle", "item", "A meshed muscle, or its mesh", true),
         input("start", "text", "A region of the mesh, or two shares of its length, such as 0:0.25", true),
         input("end", "text", "A region of the mesh, or two shares of its length, such as 0.72:1", true)},
        false, make_fibres);
}

}  // namespace matrix
