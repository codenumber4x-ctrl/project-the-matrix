#include "adapters/commands/picture_order.hpp"

#include <algorithm>
#include <format>

#include "adapters/commands/part_files.hpp"
#include "adapters/commands/scene_items.hpp"
#include "adapters/paraview/filters.hpp"
#include "core/files/yaml.hpp"
#include "core/geometry/export/export.hpp"

namespace matrix::commands {
namespace {

namespace fs = std::filesystem;
using pictures::Extent;
using pictures::Look;

/// From the library, or the field optical of a material in the project.
Outcome<Look> look_named(const Session& session, const std::string& name) {
    for (const auto& item : session.items()) {
        if (item.kind != "material" || (item.name != name && item.id != name)) continue;
        const auto text = session.text(item.file);
        if (!text) return text.problem();
        const auto content = yaml::read(text.value(), item.file);
        if (!content) return content.problem();
        if (const Json* optical = yaml::find(content.value(), {"optical"}))
            return pictures::read_look(*optical, item.name);
        return Problem{"E-NOTFOUND", std::format("The material {} does not say how it looks", item.name),
                       "Give it optical.colour and optical.roughness"};
    }
    return pictures::find_look(name);
}

/// What the camera says, else the material of the part if it has a look, else plain grey.
Outcome<ShownPart> look_of(const Session& session, const Item& part, const std::string& wanted) {
    if (!wanted.empty()) {
        const auto look = look_named(session, wanted);
        if (!look) return look.problem();
        return ShownPart{part, wanted, look.value()};
    }
    if (const auto material = part.settings.find("material");
        material != part.settings.end() && material->is_string()) {
        if (const auto look = look_named(session, *material)) return ShownPart{part, *material, look.value()};
    }
    return ShownPart{part, "plain", pictures::find_look("plain").value()};
}

/// The part that the study of this run calculates.
Outcome<Item> part_of_run(const Session& session, const Item& run) {
    const auto study = session.find(run.parent);
    if (!study) return study.problem();
    const auto text = session.text(study.value().file);
    if (!text) return text.problem();
    const auto content = yaml::read(text.value(), study.value().file);
    if (!content) return content.problem();
    const Json* part = yaml::find(content.value(), {"part", "item"});
    if (part == nullptr || !part->is_string()) {
        return Problem{"E-NOTFOUND", std::format("{} names no part of the project", study.value().name),
                       "Set part.item in it"};
    }
    return session.find(part->get<std::string>());
}

void widen(Extent& extent, const geometry::Point& low, const geometry::Point& high) {
    for (std::size_t i = 0; i < 3; ++i) {
        extent.low[i] = std::min(extent.low[i], low[i]);
        extent.high[i] = std::max(extent.high[i], high[i]);
    }
}

Extent nothing() {
    constexpr double far = std::numeric_limits<double>::infinity();
    return {.low = {{far, far, far}}, .high = {{-far, -far, -far}}};
}

Outcome<std::vector<adapters::RenderPart>> write_parts(const Session& session,
                                                       const std::vector<ShownPart>& parts,
                                                       const fs::path& folder, Extent& extent) {
    std::vector<adapters::RenderPart> made;
    for (const auto& shown : parts) {
        const auto read = read_item(session.folder(), shown.part);
        if (!read) return read.problem();
        const auto surface = geometry::joined(read.value());
        for (const auto& point : surface.points) widen(extent, point, point);
        const auto file = folder / (shown.part.id + ".ply");
        if (const auto written = geometry::export_shape(surface, file, {}); !written)
            return written.problem();
        made.push_back({shown.part.name, file, shown.look, false});
    }
    return made;
}

/// 1 becomes picture-0001 in a series.
std::string file_name_of(std::size_t number, bool series) {
    return series ? std::format("picture-{:04}", number + 1) : "picture";
}

Outcome<std::vector<double>> wanted_times(const PictureWish& wish, Progress& progress) {
    if (!wish.series) return wish.time_s ? std::vector{*wish.time_s} : std::vector<double>{};
    std::vector<double> saved;
    if (wish.run) {
        const auto facts = paraview::look(wish.result.string(), progress);
        if (!facts) return facts.problem();
        saved = facts.value().value["times"].get<std::vector<double>>();
        if (saved.empty() && wish.setup.camera.path.empty()) {
            return Problem{"E-INPUT", std::format("{} holds only one moment", wish.run->name),
                           "Save more moments in the study, or give the camera a path"};
        }
    }
    return pictures::moments_of(wish.setup, saved);
}

}  // namespace

Outcome<fs::path> result_file(const fs::path& run) {
    if (fs::is_regular_file(run)) return run;
    for (const auto* name : {"result.pvd", "result.vtkhdf", "results.vtkhdf", "result.vtu"}) {
        if (fs::exists(run / name)) return run / name;
    }
    return Problem{"E-NOTFOUND", std::format("{} holds no result", run.string()),
                   "Choose a run that has ended well"};
}

Outcome<std::vector<ShownPart>> shown_parts(const Session& session, const PictureWish& wish) {
    std::vector<ShownPart> shown;
    const auto wanted_look = [&](const Item& part) {
        for (const auto& one : wish.setup.parts) {
            if (one.part == part.name || one.part == part.id) return one.look;
        }
        return std::string();
    };
    std::vector<Item> parts;
    if (wish.run) {
        const auto part = part_of_run(session, *wish.run);
        if (!part) return part.problem();
        parts.push_back(part.value());
    } else {
        std::vector<std::string> names;
        for (const auto& one : wish.setup.parts) names.push_back(one.part);
        const auto chosen = parts_named(session, names);
        if (!chosen) return chosen.problem();
        parts = chosen.value();
    }
    for (const auto& part : parts) {
        const auto one = look_of(session, part, wanted_look(part));
        if (!one) return one.problem();
        shown.push_back(one.value());
    }
    return shown;
}

Outcome<adapters::RenderOrder> make_order(const Session& session, const PictureWish& wish,
                                          const fs::path& folder, Progress& progress) {
    const auto& setup = wish.setup;
    const auto parts = shown_parts(session, wish);
    if (!parts) return parts.problem();
    const auto times = wanted_times(wish, progress);
    if (!times) return times.problem();
    adapters::RenderOrder order{.setup = setup, .moments = {}, .note = Json::object()};
    for (auto& light : order.setup.lights) {
        if (light.file.empty()) continue;
        light.file = (session.folder() / light.file).lexically_normal().string();
        if (!fs::is_regular_file(light.file)) {
            return Problem{"E-NOTFOUND",
                           std::format("There is no picture of the surroundings at {}", light.file),
                           "Give a path from the folder of the project"};
        }
    }
    if (!wish.run) {
        auto extent = nothing();
        const auto files = write_parts(session, parts.value(), folder, extent);
        if (!files) return files.problem();
        const std::size_t count = std::max<std::size_t>(times.value().size(), 1);
        for (std::size_t i = 0; i < count; ++i) {
            const auto time = times.value().empty() ? std::nullopt : std::optional(times.value()[i]);
            order.moments.push_back({file_name_of(i, wish.series), time,
                                     stand_of(setup, extent, time.value_or(0.0)), files.value()});
        }
        return order;
    }
    const auto skins = paraview::save_skins({.source = wish.result.string(),
                                             .folder = folder.string(),
                                             .times = times.value(),
                                             .field = setup.value.value,
                                             .part = setup.value.part,
                                             .colours = setup.value.colours,
                                             .limits = setup.value.limits,
                                             .moved = setup.value.moved},
                                            progress);
    if (!skins) return skins.problem();
    const Json& made = skins.value().value;
    if (!made["field"].is_null())
        order.note["value"] = {{"field", made["field"]}, {"limits", made["limits"]}};
    // The camera sees the whole movement, and does not jump with it.
    auto extent = nothing();
    for (const auto& one : made["moments"]) widen(extent, one["low"], one["high"]);
    const auto& part = parts.value().front();
    for (std::size_t i = 0; i < made["moments"].size(); ++i) {
        const auto& one = made["moments"][i];
        const auto time = one["time_s"].is_null() ? std::nullopt : std::optional(one["time_s"].get<double>());
        order.moments.push_back(
            {file_name_of(i, wish.series),
             time,
             stand_of(setup, extent, time.value_or(0.0)),
             {{part.part.name, one["file"].get<std::string>(), part.look, !made["field"].is_null()}}});
    }
    return order;
}

}  // namespace matrix::commands
