#include "adapters/paraview/filters.hpp"

#include <algorithm>
#include <format>
#include <regex>
#include <sstream>

#include "adapters/contract/tools.hpp"
#include "core/files/atomic_write.hpp"
#include "core/files/scratch.hpp"

namespace matrix::paraview {
namespace {

namespace fs = std::filesystem;
using adapters::Call;
using adapters::Catalogue;

constexpr engine::Seconds kLongest{3600};

/// Our own Python settings would make ParaView's Python load the wrong packages.
const std::vector<std::string> kEnvironment{
    "PYTHONPATH=", "PYTHONHOME=", "PYTHONSAFEPATH=", "PYTHONNOUSERSITE=1"};

/// Messages of ParaView about the data, without colours and without those that come with every start.
std::vector<Problem> warnings_in(const std::string& printed) {
    static const std::regex colour("\x1b\\[[0-9;]*m");
    static const std::regex message(R"(^\(.*\]\s*\S+\s+(WARN|ERR)\|\s*(?:\S+ \(0x[0-9a-f]+\): )?(.*)$)");
    std::vector<Problem> found;
    std::istringstream lines(printed);
    for (std::string line; std::getline(lines, line);) {
        line = std::regex_replace(line, colour, "");
        std::smatch part;
        if (!std::regex_match(line, part, message)) continue;
        const std::string text = part[2];
        const auto says = [&](const char* words) { return text.find(words) != std::string::npos; };
        if (says("bad X server") || says("domain dependency")) continue;
        found.push_back({part[1] == "ERR" ? "E-TOOL" : "NOTE", "ParaView: " + text, "Check the new file"});
    }
    return found;
}

class ParaviewAdapter : public adapters::Adapter {
  public:
    ParaviewAdapter()
        : Adapter({.name = "paraview",
                   .does = "makes pictures, and reads, changes, and writes results",
                   .program = "pvpython",
                   .get = "pixi install -e window",
                   .window = "paraview",
                   .needed = false}) {}

    /// It comes from a package, not from a build of ours, so it lies in the environment of the window.
    [[nodiscard]] Outcome<fs::path> program() const override {
        const auto& name = card().program;
        if (const auto linked = adapters::linked_program(card().name); !linked.empty()) return linked;
        const auto tools = adapters::tools_folder();
        for (const auto& path : {tools / "paraview" / "bin" / name,
                                 tools.parent_path() / ".pixi" / "envs" / "window" / "bin" / name}) {
            if (fs::exists(path)) return path;
        }
        return Problem{"E-MISSING", "paraview is not installed", std::format("Run: {}", card().get)};
    }

    [[nodiscard]] Outcome<std::string> version() const override {
        const auto scratch = files::ScratchFolder::make();
        if (!scratch) return scratch.problem();
        const auto printed = start({"--version"}, scratch.value().path(), nullptr);
        if (!printed) return printed.problem();
        const auto& text = printed.value();
        const auto end = text.find_last_not_of(" \r\n");
        const auto space = text.find_last_of(' ', end);
        return text.substr(space == std::string::npos ? 0 : space + 1, end - space);
    }

    [[nodiscard]] Outcome<Catalogue> describe() const override {
        const auto scratch = files::ScratchFolder::make();
        if (!scratch) return scratch.problem();
        const auto file = scratch.value().path() / "catalogue.json";
        const auto printed = start({"--force-offscreen-rendering", script("list_features.py"), file.string()},
                                   scratch.value().path(), nullptr);
        if (!printed) return printed.problem();
        const auto text = files::read_all(file);
        const Json all = text ? Json::parse(text.value(), nullptr, false) : Json();
        if (!all.is_object() || !all.contains("features")) return read_error(0, printed.value());
        Catalogue found{.tool = "paraview", .version = all.value("version", ""), .features = {}};
        for (const auto& feature : all["features"]) found.features.push_back(feature);
        return found;
    }

    [[nodiscard]] Outcome<Result> call(const Call& call, const Json& feature,
                                       Progress& progress) const override {
        const auto kind = feature["kind"].get<std::string>();
        if (kind == "view" || kind == "representation") {
            return Problem{"E-INPUT", std::format("{} is a way to show data, not a function", call.function),
                           "Give its settings to SavePicture, as view or display"};
        }
        if (kind != "source" && call.source.empty()) {
            return Problem{"E-INPUT", std::format("{} needs a file to work on", call.function),
                           "Give the source"};
        }
        if ((kind == "writer" || kind == "exporter") && call.target.empty()) {
            return Problem{"E-INPUT", std::format("{} needs a new file", call.function), "Give the target"};
        }
        return do_job({{"job", "call"},
                       {"kind", kind},
                       {"group", feature["group"]},
                       {"also", feature["also"]},
                       {"function", feature["name"]},
                       {"values", call.values},
                       {"source", call.source},
                       {"target", call.target}},
                      progress);
    }

    /// Runs state.py. Paths in the job may be relative to the current folder.
    [[nodiscard]] Outcome<Result> do_job(Json job, Progress& progress) const {
        for (const auto* field : {"source", "target", "state"}) {
            if (auto path = job.value(field, ""); !path.empty())
                job[field] = fs::absolute(path).lexically_normal().string();
        }
        if (const auto folder = fs::path(job["target"].get<std::string>()).parent_path();
            !folder.empty() && !fs::is_directory(folder)) {
            return Problem{"E-NOTFOUND", std::format("There is no folder {}", folder.string()),
                           "Make it first"};
        }
        const auto scratch = files::ScratchFolder::make();
        if (!scratch) return scratch.problem();
        const auto input = scratch.value().path() / "job.json",
                   output = scratch.value().path() / "answer.json";
        if (const auto written = files::write_safely(input, job.dump()); !written) return written.problem();
        const auto printed =
            start({"--force-offscreen-rendering", script("state.py"), input.string(), output.string()},
                  scratch.value().path(), &progress);
        if (!printed) return printed.problem();
        const auto text = files::read_all(output);
        Json answer = text ? Json::parse(text.value(), nullptr, false) : Json();
        if (!answer.is_object()) return read_error(0, printed.value());
        if (const auto wrong = answer.find("problem"); wrong != answer.end()) {
            return Problem{(*wrong)["code"], (*wrong)["text"], (*wrong)["fix"]};
        }
        Result result{.value = {}, .warnings = warnings_in(printed.value())};
        for (const auto& text_of_change : answer.value("changed", Json::array())) {
            result.warnings.push_back({"NOTE", text_of_change, "Choose another format to keep all of it"});
        }
        answer.erase("changed");
        result.value = std::move(answer);
        return result;
    }

  protected:
    [[nodiscard]] std::vector<std::string> environment() const override { return kEnvironment; }

    /// Without a drawing library, ParaView only says that its last choice is missing, and crashes.
    [[nodiscard]] Problem read_error(int exit_code, const std::string& printed) const override {
        if (exit_code != 0 && printed.find("libOSMesa not found") != std::string::npos) {
            return {"E-MISSING", "This computer has no library that ParaView can draw with",
                    "On Ubuntu and WSL2, run: sudo apt install libegl-mesa0"};
        }
        return Adapter::read_error(exit_code, printed);
    }

  private:
    [[nodiscard]] static std::string script(const char* name) {
        return (fs::path(MATRIX_ADAPTERS_FOLDER) / "paraview" / name).string();
    }

    /// Gives back what it printed.
    [[nodiscard]] Outcome<std::string> start(const std::vector<std::string>& arguments,
                                             const fs::path& folder, Progress* progress) const {
        const auto path = program();
        if (!path) return path.problem();
        std::vector<std::string> command{path.value().string()};
        command.insert(command.end(), arguments.begin(), arguments.end());
        Progress nobody;
        const auto log = folder / "printed.txt";
        const auto run = adapters::run_and_tell(command, folder, log, kLongest, kEnvironment,
                                                progress != nullptr ? *progress : nobody);
        if (!run) return run.problem();
        const auto printed = files::read_all(log);
        if (!printed) return printed.problem();
        if (run.value().exit_code != 0) return read_error(run.value().exit_code, printed.value());
        return printed;
    }
};

const ParaviewAdapter& adapter() { return static_cast<const ParaviewAdapter&>(*make_adapter()); }

}  // namespace

std::shared_ptr<const adapters::Adapter> make_adapter() {
    static const auto one = std::make_shared<const ParaviewAdapter>();
    return one;
}

Outcome<Result> save_picture(const Picture& picture, Progress& progress) {
    if (std::ranges::any_of(picture.size, [](int side) { return side < 16 || side > 16384; })) {
        return Problem{"E-INPUT",
                       std::format("A picture of {} x {} cannot be made", picture.size[0], picture.size[1]),
                       "Give 16 to 16384 for each side"};
    }
    Json job{{"job", "picture"},           {"source", picture.source},
             {"target", picture.target},   {"field", picture.field},
             {"part", picture.part},       {"direction", picture.direction},
             {"size", picture.size},       {"background", picture.dark ? "dark" : "light"},
             {"colours", picture.colours}, {"moved", picture.moved},
             {"run", picture.run},         {"state", picture.state},
             {"display", picture.display}, {"view", picture.view}};
    if (picture.limits) job["limits"] = *picture.limits;
    if (picture.time_s) job["time"] = *picture.time_s;
    return adapter().do_job(std::move(job), progress);
}

Outcome<Result> export_file(const std::string& source, const std::string& target, const Json& values,
                            Progress& progress) {
    if (!fs::path(target).has_extension()) {
        return Problem{"E-INPUT", std::format("{} has no ending, so its format is not known", target),
                       "Add an ending, such as .vtkhdf, .csv, .stl, .gltf, or .x3d"};
    }
    return adapter().do_job({{"job", "export"}, {"source", source}, {"target", target}, {"values", values}},
                            progress);
}

Outcome<Result> save_skins(const Skins& skins, Progress& progress) {
    Json job{{"job", "moments"},       {"source", skins.source},   {"target", ""},
             {"folder", skins.folder}, {"times", skins.times},     {"field", skins.field},
             {"part", skins.part},     {"colours", skins.colours}, {"moved", skins.moved}};
    if (skins.limits) job["limits"] = *skins.limits;
    return adapter().do_job(std::move(job), progress);
}

Outcome<Result> look(const std::string& source, Progress& progress) {
    return adapter().do_job({{"job", "look"}, {"source", source}, {"target", ""}}, progress);
}

}  // namespace matrix::paraview
