#include "adapters/commands/picture_order.hpp"

#include <algorithm>
#include <format>
#include <limits>

#include "adapters/commands/part_files.hpp"
#include "adapters/commands/scene_items.hpp"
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
        made.push_back({shown.part.name, file, shown.look});
    }
    return made;
}

}  // namespace

Outcome<std::vector<ShownPart>> shown_parts(const Session& session, const pictures::Setup& setup) {
    std::vector<std::string> names;
    for (const auto& one : setup.parts) names.push_back(one.part);
    const auto parts = parts_named(session, names);
    if (!parts) return parts.problem();
    std::vector<ShownPart> shown;
    for (const auto& part : parts.value()) {
        const auto wanted = std::ranges::find_if(
            setup.parts, [&](const auto& one) { return one.part == part.name || one.part == part.id; });
        const auto one = look_of(session, part, wanted == setup.parts.end() ? "" : wanted->look);
        if (!one) return one.problem();
        shown.push_back(one.value());
    }
    return shown;
}

Outcome<adapters::RenderOrder> make_order(const Session& session, const pictures::Setup& setup,
                                          const fs::path& folder) {
    const auto parts = shown_parts(session, setup);
    if (!parts) return parts.problem();
    adapters::RenderOrder order{.setup = setup, .camera = {}, .parts = {}};
    for (auto& light : order.setup.lights) {
        if (light.file.empty()) continue;
        light.file = (session.folder() / light.file).lexically_normal().string();
        if (!fs::is_regular_file(light.file)) {
            return Problem{"E-NOTFOUND",
                           std::format("There is no picture of the surroundings at {}", light.file),
                           "Give a path from the folder of the project"};
        }
    }
    auto extent = nothing();
    auto files = write_parts(session, parts.value(), folder, extent);
    if (!files) return files.problem();
    order.parts = std::move(files.value());
    order.camera = stand_of(setup, extent);
    return order;
}

}  // namespace matrix::commands
