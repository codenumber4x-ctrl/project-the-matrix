#include <algorithm>
#include <format>

#include "adapters/commands/picture_order.hpp"
#include "adapters/commands/result_inputs.hpp"
#include "adapters/commands/scene_items.hpp"
#include "adapters/commands/tool_commands.hpp"
#include "adapters/contract/tools.hpp"
#include "core/files/atomic_write.hpp"
#include "core/files/scratch.hpp"
#include "core/files/yaml.hpp"

namespace matrix {
namespace {

namespace fs = std::filesystem;
using namespace inputs;
using namespace commands;
using adapters::RenderOrder;

const std::string kGroup = "Pictures with true light";
const std::vector<std::string> kViews{"front", "back", "left", "right", "above", "below", "corner"};
const std::vector<std::string> kLights{"sky", "sun", "point", "area", "surroundings"};

Outcome<Result> new_camera(Session& session, const Json& inputs, Progress&) {
    const auto name = text(inputs, "name");
    const auto item =
        add_text_item(session, "camera", "cameras", name, pictures::new_setup(name, text(inputs, "view")));
    if (!item) return item.problem();
    return Result{{{"item", item.value().id}, {"file", item.value().file}}, {}};
}

Outcome<Result> add_light(Session& session, const Json& inputs, Progress&) {
    const auto camera = choose_item(session, "camera", text(inputs, "camera"));
    if (!camera) return camera.problem();
    const auto file = camera.value().file;
    const auto before = session.text(file);
    if (!before) return before.problem();
    const auto content = yaml::read(before.value(), file);
    if (!content) return content.problem();
    Json light{{"kind", text(inputs, "kind")}, {"strength", inputs.value("strength", 1.0)}};
    for (const auto* name : {"place", "look_at", "from", "colour", "size", "file"}) {
        if (inputs.contains(name) && !inputs[name].is_null()) light[name] = inputs[name];
    }
    const Json* lights = yaml::find(content.value(), {"lights"});
    const std::size_t count = lights != nullptr && lights->is_array() ? lights->size() : 0;
    const auto after = count == 0 ? yaml::set(before.value(), {"lights"}, Json::array({light}))
                                  : yaml::set(before.value(), {"lights", std::format("[{}]", count)}, light);
    if (!after) return after.problem();
    if (const auto read = pictures::read_setup(after.value(), file); !read) return read.problem();
    if (const auto written = session.write_text(file, after.value()); !written) return written;
    return Result{{{"item", camera.value().id}, {"light", count + 1}}, {}};
}

struct Chosen {
    Item camera;
    pictures::Setup setup;
    std::shared_ptr<const adapters::Renderer> renderer;
    std::vector<Problem> notes;  ///< what the renderer leaves out
};

/// Everything that can be wrong is found here, before the first long work.
Outcome<Chosen> choose(const Session& session, const Json& inputs) {
    const auto camera = choose_item(session, "camera", text(inputs, "camera"));
    if (!camera) return camera.problem();
    const auto content = session.text(camera.value().file);
    if (!content) return content.problem();
    auto setup = pictures::read_setup(content.value(), camera.value().file);
    if (!setup) return setup.problem();
    if (inputs.contains("rays"))
        setup.value().rays = static_cast<int>(std::clamp(inputs["rays"].get<long>(), 0L, 1048576L));
    if (setup.value().rays < 1)
        return Problem{"E-INPUT", "A picture needs at least 1 ray for each point", "Give 16 or more"};
    if (inputs.contains("cores") && inputs["cores"].get<long>() < 1)
        return Problem{"E-INPUT", "A picture needs at least 1 core", "Give 1 or more as cores"};
    const auto renderer = adapters::find_renderer(setup.value().renderer);
    if (!renderer) return renderer.problem();
    if (const auto program = renderer.value()->program(); !program) return program.problem();
    Chosen chosen{camera.value(), std::move(setup.value()), renderer.value(), {}};
    const auto parts = shown_parts(session, chosen.setup);
    if (!parts) return parts.problem();
    std::vector<pictures::Look> looks;
    for (const auto& part : parts.value()) looks.push_back(part.look);
    for (const auto& misfit : chosen.renderer->does_not_fit(chosen.setup, looks)) {
        if (misfit.stops) return misfit.problem;
        chosen.notes.push_back(misfit.problem);
    }
    if (chosen.setup.lights.empty())
        chosen.notes.push_back(
            {"NOTE", "The camera has no light, so its picture is black", "Add one with AddLight"});
    return chosen;
}

/// The settings and versions stand beside the picture, so that it can be made again.
Outcome<files::Written> write_record(const Chosen& chosen, const Session& session, const RenderOrder& order,
                                     const Json& made, const fs::path& folder) {
    const auto version = chosen.renderer->version();
    Json parts = Json::array();
    for (const auto& part : order.parts) parts.push_back(part.name);
    const Json record{{"camera", chosen.camera.name},
                      {"renderer", chosen.renderer->name()},
                      {"version", version ? version.value() : "unknown"},
                      {"rays", order.setup.rays},
                      {"size", {order.setup.width, order.setup.height}},
                      {"seed", order.setup.seed},
                      {"place", order.camera.place},
                      {"look_at", order.camera.look_at},
                      {"parts", parts},
                      {"picture", made}};
    const auto camera = session.text(chosen.camera.file);
    if (!camera) return camera.problem();
    if (const auto done = files::write_safely(folder / "camera.yaml", camera.value()); !done) return done;
    return files::write_safely(folder / "picture.json", record.dump(1) + "\n");
}

Outcome<Result> render_image(Session& session, const Json& inputs, Progress& progress) {
    auto chosen = choose(session, inputs);
    if (!chosen) return chosen.problem();
    const auto shapes = files::ScratchFolder::make();
    if (!shapes) return shapes.problem();
    if (progress.tell) progress.tell(0.0, "Preparing the shapes");
    auto order = make_order(session, chosen.value().setup, shapes.value().path());
    if (!order) return order.problem();
    const auto& renderer = *chosen.value().renderer;
    order.value().cores = cores_in(inputs);
    order.value().note["camera"] = chosen.value().camera.name;
    if (const auto text = session.text(adapters::kToolSettings)) {
        const auto all = adapters::tool_settings_in(text.value());
        if (!all) return all.problem();
        order.value().settings = all.value().value(renderer.name(), Json::object());
    }
    auto item = new_result(session, "picture", chosen.value().camera);
    if (!item) return item.problem();
    const auto folder = session.folder() / item.value().file;
    const auto give_up = [&](const Problem& problem) {
        std::error_code ignored;
        fs::remove_all(folder, ignored);
        return problem;
    };
    const auto made = renderer.render(order.value(), folder, progress);
    if (progress.stop) return give_up({"E-TOOL", "Stopped before the picture was ready", "Render again"});
    if (!made) return give_up(made.problem());
    const Json facts{{"file", item.value().file + "/picture.png"},
                     {"light", item.value().file + "/picture.exr"},
                     {"seconds", made.value().seconds},
                     {"mean_light", made.value().mean_light}};
    if (const auto done = write_record(chosen.value(), session, order.value(), facts, folder); !done)
        return give_up(done.problem());
    item.value().settings = {{"renderer", renderer.name()}};
    if (const auto added = session.put(item.value()); !added) return give_up(added.problem());
    return Result{{{"item", item.value().id},
                   {"name", item.value().name},
                   {"folder", item.value().file},
                   {"picture", facts}},
                  std::move(chosen.value().notes)};
}

Outcome<Result> check_camera(Session& session, const Json& inputs, Progress&) {
    const auto chosen = choose(session, inputs);
    Result result{{{"ready", static_cast<bool>(chosen)}, {"problems", Json::array()}}, {}};
    std::vector<Problem> found = chosen ? chosen.value().notes : std::vector{chosen.problem()};
    for (const auto& one : found)
        result.value["problems"].push_back({{"code", one.code}, {"text", one.text}, {"fix", one.fix}});
    if (chosen) result.value["renderer"] = chosen.value().renderer->label();
    return result;
}

Outcome<Result> list_looks(Session&, const Json&, Progress&) {
    Json renderers = Json::array();
    for (const auto& one : adapters::list_renderers()) {
        const auto program = one->program();
        renderers.push_back({{"name", one->name()},
                             {"label", one->label()},
                             {"installed", static_cast<bool>(program)},
                             {"fix", program ? "" : program.problem().fix}});
    }
    return Result{
        {{"looks", pictures::look_names()}, {"lights", kLights}, {"views", kViews}, {"renderers", renderers}},
        {}};
}

}  // namespace

void add_render_commands() {
    const auto camera = maybe("camera", "text", "A camera of the project. The only one if left out");
    const auto rays = maybe("rays", "whole", "For each point, in place of the number in the camera");
    const auto cores = maybe("cores", "whole", "Processor cores. All of them if left out");
    add_command({.name = "NewCamera",
                 .group = kGroup,
                 .label = "Camera",
                 .help = "Adds a camera with light, which can take a picture at once.",
                 .inputs = {needed("name", "text", "Letters, digits, - and _"),
                            maybe("view", "choice", "From where it looks at the parts", "front", kViews)},
                 .changes_project = true,
                 .command_line = "matrix camera new NAME",
                 .python = "project.add_camera(name)"},
                new_camera);
    add_command(
        {.name = "AddLight",
         .group = kGroup,
         .label = "Light",
         .help = "Adds a light to a camera.",
         .inputs = {camera, InputInfo{"kind", "choice", "What gives the light", true, nullptr, kLights},
                    maybe("strength", "number",
                          "1 makes a white surface white. For a lamp at a place, 1 m away", 1.0),
                    maybe("place", "table", "Three lengths, for a point or area lamp"),
                    maybe("look_at", "table", "Three lengths, where an area lamp points"),
                    maybe("from", "table", "Three numbers, the direction to the sun"),
                    maybe("colour", "table", "Red, green, and blue, from 0 to 1"),
                    maybe("size", "length", "Side of an area lamp"),
                    maybe("file", "text", "Picture of the surroundings, from the folder of the project")},
         .changes_project = true,
         .command_line = "matrix camera light KIND",
         .python = "camera.add_light(kind)"},
        add_light);
    add_command({.name = "RenderImage",
                 .group = kGroup,
                 .label = "Render image",
                 .help = "Makes one picture with true light, and keeps it with its settings.",
                 .inputs = {camera, rays, cores},
                 .changes_project = true,
                 .is_long = true,
                 .command_line = "matrix render --camera front",
                 .python = "camera.render()"},
                render_image);
    add_command({.name = "CheckCamera",
                 .group = kGroup,
                 .label = "Check camera",
                 .help = "Finds what would stop a picture, and what its renderer cannot do.",
                 .inputs = {camera},
                 .is_long = true,
                 .command_line = "matrix camera check --camera front",
                 .python = "camera.check()"},
                check_camera);
    add_command({.name = "ListLooks",
                 .group = kGroup,
                 .label = "Looks",
                 .help = "Lists the looks, lights, views, and renderers to choose from.",
                 .inputs = {},
                 .needs_project = false,
                 .command_line = "matrix camera looks",
                 .python = "mx.looks()"},
                list_looks);
}

}  // namespace matrix
