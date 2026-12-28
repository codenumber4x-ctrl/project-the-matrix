// A few commands with the names and inputs of docs/modules/commands.md, for work on the window until the real ones
// are there.
#include <chrono>
#include <thread>

#include "core/commands/session.hpp"

namespace matrix {

namespace {

InputInfo in(const char* name, const char* kind, const char* help, bool required = true, Json standard = nullptr,
             std::vector<std::string> choices = {}) {
    return {name, kind, help, required, std::move(standard), std::move(choices)};
}

const InputInfo kItem = in("item", "item", "The item in the outline.");

Handler change(const std::function<void(Item&, const Json&)>& how) {
    return [how](Session& session, const Json& inputs, Progress&) -> Outcome<Result> {
        auto item = session.find(inputs["item"].get<std::string>());
        if (!item) return item.problem();
        how(item.value(), inputs);
        return session.put(item.value());
    };
}

Handler make(const std::string& kind) {
    return [kind](Session& session, const Json& inputs, Progress&) -> Outcome<Result> {
        Item item;
        item.id = session.new_id(kind);
        item.kind = kind;
        item.name = inputs.value("name", item.id);
        item.state = "ok";
        return session.put(item);
    };
}

/// Counts to ten, so that progress and Cancel can be seen.
Outcome<Result> take_time(Session&, const Json&, Progress& progress) {
    for (int i = 0; i < 10; ++i) {
        if (progress.stop) return Problem{"E-STOPPED", "Stopped by the user", "Start it again"};
        if (progress.tell) progress.tell(i / 10.0, "Part " + std::to_string(i + 1) + " of 10");
        std::this_thread::sleep_for(std::chrono::milliseconds(120));
    }
    return Result{};
}

CommandInfo about(const char* name, const char* group, const char* label, const char* help, std::vector<InputInfo> inputs,
                  const char* line, const char* python) {
    CommandInfo info;
    info.name = name;
    info.group = group;
    info.label = label;
    info.help = help;
    info.inputs = std::move(inputs);
    info.changes_project = true;
    info.command_line = line;
    info.python = python;
    return info;
}

void add_stand_in_commands() {
    const char* kProject = "Project";
    auto info = about("NewProject", kProject, "New project", "Makes a folder for a new project.",
                      {in("path", "path", "Folder of the new project."), in("name", "text", "Name of the project.", false)},
                      "matrix new NAME", "mx.new(path)");
    info.needs_project = info.changes_project = false;
    add_command(info, [](Session& session, const Json& inputs, Progress&) {
        return session.open(inputs["path"].get<std::string>());
    });
    add_command(about("RenameItem", kProject, "Rename", "Gives an item another name. Its ID stays.",
                      {kItem, in("name", "text", "The new name.")}, "matrix rename ITEM NAME", "item.rename(name)"),
                change([](Item& item, const Json& inputs) { item.name = inputs["name"]; }));
    add_command(about("SuppressItem", kProject, "Suppress", "Leaves an item out of studies without deleting it.",
                      {kItem, in("on", "flag", "Off takes it back.", false, true)}, "matrix suppress ITEM",
                      "item.suppressed = True"),
                change([](Item& item, const Json& inputs) { item.suppressed = inputs.value("on", true); }));
    add_command(about("DeleteItem", kProject, "Delete", "Removes an item from the project.", {kItem}, "matrix delete ITEM",
                      "item.delete()"),
                [](Session& session, const Json& inputs, Progress&) { return session.remove(inputs["item"]); });
    add_command(about("DuplicateItem", kProject, "Duplicate", "Makes a copy of an item.",
                      {kItem, in("name", "text", "Name of the copy.", false)}, "matrix duplicate ITEM NAME",
                      "item.duplicate(name)"),
                [](Session& session, const Json& inputs, Progress&) -> Outcome<Result> {
                    auto item = session.find(inputs["item"]);
                    if (!item) return item.problem();
                    item.value().id = session.new_id(item.value().kind);
                    item.value().name = inputs.value("name", item.value().name + " copy");
                    return session.put(item.value());
                });
    add_command(about("SetValue", kProject, "Set a value", "Changes one setting of an item.",
                      {kItem, in("name", "text", "Name of the setting."), in("value", "text", "The new value, with its unit.")},
                      "matrix set ITEM.NAME=VALUE", "item.name = value"),
                change([](Item& item, const Json& inputs) {
                    std::string path = "/" + inputs["name"].get<std::string>();
                    for (auto& letter : path) letter = letter == '.' ? '/' : letter;
                    item.settings[Json::json_pointer(path)] = inputs["value"];
                }));
    add_command(about("ImportFile", "Shapes, robots, and environments", "Import",
                      "Brings a shape into the project. The original file is never changed.",
                      {in("path", "path", "STL, OBJ, or STEP."),
                       in("units", "choice", "STL and OBJ files hold no unit, so it must be said.", true, nullptr, {"mm", "cm", "m", "in"})},
                      "matrix import FILE", "project.import_file(path)"),
                [](Session& session, const Json& inputs, Progress&) -> Outcome<Result> {
                    const std::filesystem::path path = inputs["path"].get<std::string>();
                    if (!std::filesystem::exists(path)) {
                        return Problem{"E-NOTFOUND", "There is no file " + path.string(), "Check the name"};
                    }
                    Item item;
                    item.id = session.new_id("part");
                    item.kind = "part";
                    item.name = path.stem();
                    item.file = path;
                    item.state = "ok";
                    item.settings["units"] = inputs["units"];
                    return session.put(item);
                });
    info = about("GenerateMesh", "Repair and mesh", "Generate mesh", "Fills a part with elements for the solvers.",
                 {in("part", "item", "The part to mesh."),
                  in("size", "length", "Length of an edge, such as 3 mm. Left out: 1/20 of the part.", false),
                  in("max_change", "length", "How far the skin may move.", false),
                  in("mesher", "choice", "Automatic takes the best one that is installed.", false, "automatic", {"automatic", "ftetwild"}),
                  in("cores", "whole", "Processor cores.", false, 2)},
                 "matrix mesh PART --size 3mm", "part.mesh(size)");
    info.is_long = true;
    add_command(info, take_time);
    add_command(about("NewStudy", "Studies and runs", "New study", "Says what to calculate.",
                      {in("name", "text", "Name of the study.")}, "matrix study new NAME", "project.add_study(name)"),
                make("study"));
    info = about("RunStudy", "Studies and runs", "Run", "Starts a study in the background.",
                 {in("study", "item", "The study to run.")}, "matrix run STUDY", "study.run()");
    info.is_long = true;
    add_command(info, take_time);
    info = about("CheckStudy", "Studies and runs", "Check", "Finds everything that would stop or weaken the study.",
                 {in("study", "item", "The study to check.")}, "matrix check STUDY", "study.check()");
    info.changes_project = false;
    add_command(info, [](Session&, const Json&, Progress&) -> Outcome<Result> {
        return Problem{"E-MISSING", "FEBio is not installed", "Run: matrix install febio"};
    });
    add_command(about("AddCondition", "Physics and materials", "Add a hold or load", "Holds or presses a region.",
                      {in("study", "item", "The study."),
                       in("kind", "choice", "What it does.", true, nullptr, {"hold", "load", "pressure"}),
                       in("region", "text", "Name of the region."),
                       in("value", "force", "Such as 20 N. Not for a hold.", false)},
                      "matrix physics load REGION 20N", "study.add_load(region, value)"),
                make("condition"));
    add_command(about("SetMaterial", "Physics and materials", "Material", "Chooses what a part is made of.",
                      {in("part", "item", "The part."), in("material", "text", "Name of a material.")},
                      "matrix material set PART NAME", "part.material = name"),
                [](Session& session, const Json& inputs, Progress&) -> Outcome<Result> {
                    auto item = session.find(inputs["part"]);
                    if (!item) return item.problem();
                    item.value().settings["material"] = inputs["material"];
                    return session.put(item.value());
                });
    info = about("CheckComputer", "Tools, clusters, and plugins", "System check", "Looks at the tools of this computer.", {},
                 "matrix doctor", "mx.doctor()");
    info.needs_project = info.changes_project = false;
    add_command(info, [](Session&, const Json&, Progress&) -> Outcome<Result> {
        return Result{{{"tools",
                        {{{"name", "fTetWild"}, {"state", "installed"}, {"version", "8118f81"}},
                         {{"name", "FEBio"}, {"state", "installed"}, {"version", "4.13"}},
                         {{"name", "Project Chrono"}, {"state", "missing"}}}}},
                      {}};
    });
    info = about("Plot", "Results, sound, and pictures", "Plot", "Draws values over time.",
                 {in("run", "item", "The run.")}, "matrix plot STUDY --value force", "run.plot(value)");
    info.changes_project = false;
    add_command(info, [](Session&, const Json&, Progress&) -> Outcome<Result> {
        return Result{{{"x", {{"name", "Time"}, {"unit", "s"}, {"values", {0.0, 0.2, 0.4, 0.6, 0.8, 1.0}}}},
                       {"curves",
                        {{{"name", "Force at the hip"}, {"unit", "N"}, {"values", {0, 137, 274, 410, 547, 684}}},
                         {{"name", "Force at the knee"}, {"unit", "N"}, {"values", {0, -137, -274, -410, -547, -684}}}}}},
                      {}};
    });
}

// By itself when the program starts, so that no other file has to know about it.
const bool ready = (add_stand_in_commands(), true);

}  // namespace

}  // namespace matrix
