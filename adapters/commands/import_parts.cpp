#include "adapters/commands/import_parts.hpp"

#include <algorithm>
#include <format>

#include "core/geometry/formats/table.hpp"
#include "core/geometry/formats/text.hpp"
#include "core/geometry/import/cad.hpp"
#include "core/geometry/import/unit.hpp"

namespace matrix::commands {
namespace {

namespace fs = std::filesystem;

/// One file to read, and what the user or a parts.json says about it.
struct Source {
    fs::path path;
    std::string name;
    std::string units;
    Json facts = Json::object();  ///< kind, side, source, licence
};

/// The items that one file gives. They have no IDs yet, and the mesh of a part follows it.
struct Read {
    std::vector<Item> items;
    std::vector<Problem> warnings;
    std::optional<Problem> problem;
};

bool can_read(const fs::path& path) {
    return geometry::is_cad(path) || geometry::formats::find_format(path) != nullptr;
}

Outcome<std::vector<Source>> sources_in(const fs::path& folder, const Source& given) {
    std::vector<Source> list;
    if (const auto text = files::read_all(folder / "parts.json")) {
        const auto data = Json::parse(text.value(), nullptr, false);
        const Problem damaged{"E-READ", std::format("{} is damaged", (folder / "parts.json").string()),
                              "Fetch the parts again"};
        if (!data.is_object() || !data.contains("parts") || !data["parts"].is_array()) return damaged;
        for (const auto& part : data["parts"]) {
            const auto file = text_of(part, "file");
            // Only files of this folder: a list from someone else must not point elsewhere.
            if (file.empty() || fs::path(file).filename() != file) return damaged;
            Source source = given;
            source.path = folder / file;
            source.name = text_of(part, "name");
            if (source.units.empty()) source.units = text_of(data, "unit");
            for (const auto* fact : {"kind", "side"}) {
                if (!source.facts.contains(fact) && part.contains(fact)) source.facts[fact] = part[fact];
            }
            for (const auto* fact : {"source", "licence"}) {
                if (data.contains(fact)) source.facts[fact] = data[fact];
            }
            if (part.contains("credit"))
                source.facts["source"] = part["credit"];  // some have makers of their own
            list.push_back(std::move(source));
        }
        return list;
    }
    std::error_code error;
    for (const auto& entry : fs::directory_iterator(folder, error)) {
        if (!entry.is_regular_file() || !can_read(entry.path())) continue;
        Source source = given;
        source.path = entry.path();
        list.push_back(std::move(source));
    }
    if (list.empty()) {
        return Problem{"E-READ", std::format("{} holds no shapes or meshes", folder.string()),
                       "Choose another folder"};
    }
    std::ranges::sort(list, {}, &Source::path);
    return list;
}

Item part_from(const Source& source, const std::string& name) {
    Item part;
    part.kind = "part";
    part.name = name;
    part.settings = source.facts;
    if (!part.settings.contains("kind")) part.settings["kind"] = "other";
    part.settings["original"] = fs::absolute(source.path).lexically_normal().string();
    if (!source.units.empty()) part.settings["original_units"] = source.units;
    return part;
}

/// Reads one file and copies it. Runs beside others, and does not touch the session.
Read read_source(const fs::path& folder, const Source& source, double fineness_m) {
    Read result;
    const auto fail = [&](const Problem& problem) {
        result.problem = problem;
        return result;
    };
    auto unit = unit_in(Json{{"units", source.units}}, "units");
    if (!unit) return fail(unit.problem());
    const auto ending = geometry::formats::ending_of(source.path);
    const bool cad = geometry::is_cad(source.path);
    if (cad && ending != ".brep") unit.value().reset();  // these say it themselves
    const auto imported =
        geometry::import_file(source.path, {.unit = unit.value(), .fineness_m = fineness_m});
    if (!imported) return fail(imported.problem());
    const auto original = keep_copy(folder, source.path);
    if (!original) return fail(original.problem());
    result.warnings = imported.value().warnings;

    const auto& bodies = imported.value().parts;
    const auto stem = source.name.empty() ? source.path.stem().string() : source.name;
    for (std::size_t i = 0; i < bodies.size(); ++i) {
        const auto& body = bodies[i];
        auto name = !body.name.empty() && bodies.size() > 1 ? body.name : stem;
        if (body.name.empty() && bodies.size() > 1) name += std::format(" {}", i + 1);
        auto part = part_from(source, name);
        part.settings["units"] = imported.value().unit;
        part.file = original.value().file;
        part.settings["fingerprint"] = original.value().fingerprint;
        part.settings["original_fingerprint"] = original.value().fingerprint;
        geometry::Imported alone{.format = imported.value().format,
                                 .unit = imported.value().unit,
                                 .parts = {body},
                                 .warnings = {}};
        if (cad) {
            // Triangles of the exact faces are kept beside the original, so that nobody has to cut them
            // again.
            const auto metre = units::parse_unit("m");
            const auto cut =
                keep(folder, file_name(name) + ".ply",
                     geometry::formats::write_ply(body.surface, geometry::unit_note(metre.value())));
            if (!cut) return fail(cut.problem());
            part.file = cut.value().file;
            part.settings["fingerprint"] = cut.value().fingerprint;
            part.settings["units"] = "m";
            part.settings["cad_file"] = original.value().file;
            if (fineness_m > 0.0) part.settings["fineness_m"] = fineness_m;
        }
        const auto check = geometry::check_imported(alone);
        describe(part, check);
        result.items.push_back(part);
        if (!body.mesh) continue;
        Item mesh;
        mesh.kind = "mesh";
        mesh.name = name + " mesh";
        mesh.file = part.file;
        mesh.settings = {{"units", imported.value().unit},
                         {"mesher", "imported"},
                         {"fingerprint", original.value().fingerprint}};
        describe_mesh(mesh, facts_of(check), check.problems);
        result.items.push_back(mesh);
    }
    return result;
}

}  // namespace

Outcome<Result> import_parts(Session& session, const Json& inputs, Progress& progress) {
    const auto fineness = above_zero(inputs, "fineness", units::kLength);
    if (!fineness) return fineness.problem();
    if (const auto unit = unit_in(inputs, "units"); !unit) return unit.problem();
    Source given{.path = {}, .name = text_of(inputs, "name"), .units = text_of(inputs, "units")};
    if (const auto kind = text_of(inputs, "kind"); !kind.empty()) given.facts["kind"] = kind;
    std::vector<Source> sources;
    for (const auto& word : list_of(inputs, "path")) {
        std::error_code ignored;
        if (!fs::is_directory(word, ignored)) {
            sources.push_back(given);
            sources.back().path = word;
            continue;
        }
        const auto found = sources_in(word, given);
        if (!found) return found.problem();
        sources.insert(sources.end(), found.value().begin(), found.value().end());
    }
    if (sources.empty()) return Problem{"E-INPUT", "No file was named", "Give a file or a folder"};
    if (sources.size() > 1 && !given.name.empty()) {
        return Problem{"E-INPUT", "One name cannot stand for several files", "Leave the name out"};
    }

    // Copies are named one after another, so that the same files always get the same names.
    std::vector<Read> reads(sources.size());
    const auto folder = session.folder();
    for (std::size_t i = 0; i < sources.size() && !progress.stop; ++i) {
        tell(progress, static_cast<double>(i) / static_cast<double>(sources.size()),
             sources[i].path.filename().string());
        reads[i] = read_source(folder, sources[i], fineness.value());
    }
    if (progress.stop)
        return Problem{"E-TOOL", "The import was stopped", "The project is unchanged. Import again"};

    Json items = Json::array(), failed = Json::array();
    Result result;
    for (std::size_t i = 0; i < reads.size(); ++i) {
        if (const auto& problem = reads[i].problem) {
            if (reads.size() == 1) return *problem;
            failed.push_back({{"file", sources[i].path.string()},
                              {"code", problem->code},
                              {"text", problem->text},
                              {"fix", problem->fix}});
            result.warnings.push_back(*problem);
        }
        std::string part;
        for (auto& item : reads[i].items) {
            item.id = session.new_id(item.kind);
            if (item.kind == "part") part = item.id;
            if (item.kind == "mesh") item.parent = part;
            if (const auto put = session.put(item); !put) return put.problem();
            items.push_back(item.id);
        }
        result.warnings.insert(result.warnings.end(), reads[i].warnings.begin(), reads[i].warnings.end());
    }
    if (items.empty()) {
        return Problem{"E-READ",
                       std::format("None of the {} files could be read. The first: {}", reads.size(),
                                   reads.front().problem->text),
                       reads.front().problem->fix};
    }
    result.value = {{"items", items}, {"failed", failed}};
    return result;
}

Outcome<Result> refresh_part(Session& session, const Json& inputs, Progress& progress) {
    auto found = session.find(text_of(inputs, "item"));
    if (!found) return found.problem();
    auto& part = found.value();
    const auto original = text_of(part.settings, "original");
    if (part.kind != "part" || original.empty()) {
        return Problem{"E-INPUT", std::format("{} did not come from a file", part.name),
                       "Choose an imported part"};
    }
    const auto data = files::read_all(original);
    if (!data) return data.problem();
    tell(progress, -1.0, "Reading " + original);
    const auto fineness_m = part.settings.value("fineness_m", 0.0);
    auto read = read_source(
        session.folder(),
        {.path = original, .name = part.name, .units = text_of(part.settings, "original_units")}, fineness_m);
    if (read.problem) return *read.problem;
    std::erase_if(read.items, [](const Item& item) { return item.kind != "part"; });
    // A CAD file may hold several parts. Names tell them apart, and one that is not sure is not accepted.
    auto fresh = read.items.begin();
    if (read.items.size() > 1) {
        fresh = std::ranges::find(read.items, part.name, &Item::name);
        if (fresh == read.items.end() || std::ranges::count(read.items, part.name, &Item::name) > 1) {
            return Problem{"E-READ", std::format("{} no longer has one part called {}", original, part.name),
                           "Import the file again"};
        }
    }
    const bool same =
        text_of(fresh->settings, "original_fingerprint") == text_of(part.settings, "original_fingerprint");
    if (same) return Result{{{"item", part.id}, {"changed", false}}, read.warnings};
    const auto old = part;
    for (const auto* fact : {"kind", "side", "source", "licence"}) {
        fresh->settings.erase(fact);
        if (part.settings.contains(fact)) fresh->settings[fact] = part.settings[fact];
    }
    part.file = fresh->file;
    part.state = fresh->state;
    part.note = fresh->note;
    part.settings = fresh->settings;
    if (const auto put = session.put(part); !put) return put.problem();
    if (const auto marked = mark_meshes(session, part.id, "The shape was read again and has changed");
        !marked)
        return marked;
    return Result{{{"item", part.id},
                   {"changed", true},
                   {"volume_before_m3", old.settings.value("volume_m3", 0.0)},
                   {"volume_m3", part.settings.value("volume_m3", 0.0)}},
                  read.warnings};
}

}  // namespace matrix::commands
