#include <algorithm>
#include <format>

#include "adapters/commands/picture_order.hpp"
#include "adapters/commands/result_inputs.hpp"
#include "adapters/commands/scene_items.hpp"
#include "adapters/commands/tool_commands.hpp"
#include "adapters/contract/tools.hpp"
#include "core/files/yaml.hpp"
#include "core/units/quantity.hpp"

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
    PictureWish wish;
    std::shared_ptr<const adapters::Renderer> renderer;
    std::vector<Problem> notes;  ///< what the renderer leaves out
};

/// Everything that can be wrong is found here, before the first long work.
Outcome<Chosen> choose(const Session& session, const Json& inputs) {
    const auto camera = choose_item(session, "camera", text(inputs, "camera"));
    if (!camera) return camera.problem();
    Chosen chosen{.camera = camera.value(), .wish = {}, .renderer = {}, .notes = {}};
    const auto content = session.text(chosen.camera.file);
    if (!content) return content.problem();
    auto setup = pictures::read_setup(content.value(), chosen.camera.file);
    if (!setup) return setup.problem();
    chosen.wish.setup = std::move(setup.value());
    if (inputs.contains("rays"))
        chosen.wish.setup.rays = static_cast<int>(std::clamp(inputs["rays"].get<long>(), 0L, 1048576L));
    if (chosen.wish.setup.rays < 1)
        return Problem{"E-INPUT", "A picture needs at least 1 ray for each point", "Give 16 or more"};
    if (const auto run = text(inputs, "run"); !run.empty()) {
        const auto item = find_run(session, run);
        if (!item) return item.problem();
        chosen.wish.run = item.value();
        const auto file = result_file(session.folder() / item.value().file);
        if (!file) return file.problem();
        chosen.wish.result = file.value();
    }
    const auto renderer = adapters::find_renderer(chosen.wish.setup.renderer);
    if (!renderer) return renderer.problem();
    chosen.renderer = renderer.value();
    const auto parts = shown_parts(session, chosen.wish);
    if (!parts) return parts.problem();
    std::vector<pictures::Look> looks;
    for (const auto& part : parts.value()) looks.push_back(part.look);
    for (const auto& misfit : chosen.renderer->does_not_fit(chosen.wish.setup, looks)) {
        if (misfit.stops) return misfit.problem;
        chosen.notes.push_back(misfit.problem);
    }
    if (chosen.wish.setup.lights.empty())
        chosen.notes.push_back(
            {"NOTE", "The camera has no light, so its picture is black", "Add one with AddLight"});
    return chosen;
}

Json as_json(const std::vector<adapters::MadePicture>& made, const std::string& folder) {
    Json rows = Json::array();
    for (const auto& one : made) {
        rows.push_back({{"picture", folder + "/" + one.name + ".png"},
                        {"light", folder + "/" + one.name + ".exr"},
                        {"time_s", one.time_s ? Json(*one.time_s) : Json()},
                        {"seconds", one.seconds},
                        {"mean_light", one.mean_light}});
    }
    return rows;
}

/// The settings and versions stand beside the pictures, so that they can be made again.
Outcome<files::Written> write_record(const Chosen& chosen, const Session& session, const RenderOrder& order,
                                     const Json& made, const std::string& state, const fs::path& folder) {
    const auto version = chosen.renderer->version();
    Json moments = Json::array();
    for (const auto& one : order.moments) {
        moments.push_back({{"name", one.name},
                           {"time_s", one.time_s ? Json(*one.time_s) : Json()},
                           {"place", one.camera.place},
                           {"look_at", one.camera.look_at}});
    }
    const Json record{{"camera", chosen.camera.name},
                      {"run", chosen.wish.run ? Json(chosen.wish.run->id) : Json()},
                      {"state", state},
                      {"renderer", chosen.renderer->name()},
                      {"version", version ? version.value() : "unknown"},
                      {"rays", order.setup.rays},
                      {"size", {order.setup.width, order.setup.height}},
                      {"seed", order.setup.seed},
                      {"note", order.note},
                      {"moments", moments},
                      {"pictures", made}};
    if (const auto done =
            files::write_safely(folder / "camera.yaml", session.text(chosen.camera.file).value());
        !done)
        return done;
    return files::write_safely(folder / "picture.json", record.dump(1) + "\n");
}

Outcome<Result> take(Session& session, const Json& inputs, Chosen chosen, Progress& progress) {
    auto item = new_result(session, "picture", chosen.camera);
    if (!item) return item.problem();
    const auto folder = session.folder() / item.value().file;
    const auto give_up = [&](const Problem& problem) {
        std::error_code ignored;
        fs::remove_all(folder, ignored);
        return problem;
    };
    const auto shapes = folder / "shapes";
    std::error_code failed;
    fs::create_directory(shapes, failed);
    if (progress.tell) progress.tell(0.0, "Preparing the shapes");
    // Its own words must not count as shares of the pictures.
    auto order = make_order(session, chosen.wish, shapes, progress);
    if (!order) return give_up(order.problem());
    order.value().cores = cores_in(inputs);
    if (const auto text = session.text(adapters::kToolSettings)) {
        const auto all = adapters::tool_settings_in(text.value());
        if (!all) return give_up(all.problem());
        order.value().settings = all.value().value(chosen.renderer->name(), Json::object());
    }
    order.value().note["camera"] = chosen.camera.name;
    if (chosen.wish.run) order.value().note["run"] = chosen.wish.run->id;
    const auto made = chosen.renderer->render(order.value(), folder, progress);
    if (!made) return give_up(made.problem());
    if (made.value().empty())
        return give_up({"E-TOOL", "Stopped before the first picture was ready", "Render again"});
    const bool whole = made.value().size() == order.value().moments.size();
    const Json rows = as_json(made.value(), item.value().file);
    if (const auto done =
            write_record(chosen, session, order.value(), rows, whole ? "ok" : "stopped", folder);
        !done)
        return done.problem();
    if (!whole) {
        item.value().state = "warning";
        item.value().note =
            std::format("Stopped after {} of {} pictures", made.value().size(), order.value().moments.size());
        chosen.notes.push_back({"NOTE", item.value().note, "The finished pictures are kept"});
    }
    item.value().settings = {{"count", made.value().size()}, {"renderer", chosen.renderer->name()}};
    if (chosen.wish.run) item.value().settings["of"] = chosen.wish.run->id;
    if (const auto added = session.put(item.value()); !added) return added;
    return Result{{{"item", item.value().id},
                   {"name", item.value().name},
                   {"folder", item.value().file},
                   {"state", whole ? "ok" : "stopped"},
                   {"pictures", rows}},
                  std::move(chosen.notes)};
}

std::optional<double> seconds(const Json& inputs, const char* name) {
    const auto words = text(inputs, name);
    if (words.empty()) return std::nullopt;
    const auto time = units::parse_quantity(words, units::kTime);
    return time ? std::optional(time.value().si) : std::nullopt;
}

Outcome<Result> render_image(Session& session, const Json& inputs, Progress& progress) {
    auto chosen = choose(session, inputs);
    if (!chosen) return chosen.problem();
    chosen.value().wish.time_s = seconds(inputs, "time");
    return take(session, inputs, std::move(chosen.value()), progress);
}

Outcome<Result> render_film(Session& session, const Json& inputs, Progress& progress) {
    auto chosen = choose(session, inputs);
    if (!chosen) return chosen.problem();
    auto& series = chosen.value().wish.setup.series;
    if (const auto from = seconds(inputs, "from")) series.from_s = from;
    if (const auto to = seconds(inputs, "to")) series.to_s = to;
    if (const auto every = seconds(inputs, "every")) series.every_s = *every, series.each = 1;
    if (inputs.contains("each"))
        series.each = static_cast<int>(std::max(1L, inputs["each"].get<long>())), series.every_s = 0;
    chosen.value().wish.series = true;
    return take(session, inputs, std::move(chosen.value()), progress);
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
    const auto run =
        maybe("run", "item", "Shows this run, or the last run of a study. Else the parts as they are");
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
    add_command(
        {.name = "RenderImage",
         .group = kGroup,
         .label = "Render image",
         .help = "Makes one picture with true light, and keeps it with its settings.",
         .inputs = {run, camera, maybe("time", "time", "The moment of the run. The last one if left out"),
                    rays, cores},
         .changes_project = true,
         .is_long = true,
         .command_line = "matrix render STUDY --camera front",
         .python = "run.render(camera)"},
        render_image);
    add_command(
        {.name = "RenderAnimation",
         .group = kGroup,
         .label = "Render film",
         .help = "Makes a series of pictures over the time of a run, or along the path of the camera.",
         .inputs = {run, camera, maybe("from", "time", "The first moment"),
                    maybe("to", "time", "The last moment"),
                    maybe("every", "time", "Time between two pictures. Each saved moment if left out"),
                    maybe("each", "whole", "2 takes only each second saved moment"), rays, cores},
         .changes_project = true,
         .is_long = true,
         .command_line = "matrix render STUDY --film",
         .python = "run.film(camera)"},
        render_film);
    add_command({.name = "CheckCamera",
                 .group = kGroup,
                 .label = "Check camera",
                 .help = "Finds what would stop a picture, and what its renderer cannot do.",
                 .inputs = {run, camera},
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
