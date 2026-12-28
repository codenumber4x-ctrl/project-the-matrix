#include "adapters/mitsuba/adapter.hpp"

#include <format>

#include "adapters/contract/tools.hpp"
#include "core/files/atomic_write.hpp"
#include "core/files/scratch.hpp"

namespace matrix::mitsuba {
namespace {

namespace fs = std::filesystem;
using adapters::Call;
using adapters::Catalogue;

/// Fast on the processor. scalar_rgb is for computers without LLVM.
constexpr const char* kVariant = "llvm_ad_rgb";

std::string script(const char* name) {
    return (fs::path(MATRIX_ADAPTERS_FOLDER) / "mitsuba" / name).string();
}

class MitsubaAdapter : public adapters::Adapter {
  public:
    MitsubaAdapter()
        : Adapter({.name = "mitsuba",
                   .does = "makes pictures from true light",
                   .program = "python",
                   .get = "pixi run -e render mitsuba",
                   .window = {},
                   .needed = false}) {}

    [[nodiscard]] Outcome<fs::path> program() const override {
        if (const auto linked = adapters::linked_program("mitsuba"); !linked.empty()) return linked;
        const auto tools = adapters::tools_folder();
        for (const auto& path :
             {tools / "mitsuba" / "bin" / "python",
              tools.lexically_normal().parent_path() / ".pixi" / "envs" / "render" / "bin" / "python"}) {
            if (fs::exists(path)) return path;
        }
        return Problem{"E-MISSING", "mitsuba is not installed", std::format("Run: {}", card().get)};
    }

    [[nodiscard]] Outcome<std::string> version() const override {
        auto printed = start({"-I", "-c", "import mitsuba; print(mitsuba.__version__)"}, nullptr);
        if (printed) printed.value().erase(printed.value().find_last_not_of(" \r\n") + 1);
        return printed;
    }

    /// The names come from Mitsuba itself. What each setting means stands only in the notes of its source.
    [[nodiscard]] Outcome<Catalogue> describe() const override {
        const auto source = adapters::tools_folder() / "mitsuba" / "source";
        if (!fs::is_directory(source)) {
            return Problem{"E-MISSING", "The notes on Mitsuba's settings are missing",
                           std::format("Run: {}", card().get)};
        }
        const auto scratch = files::ScratchFolder::make();
        if (!scratch) return scratch.problem();
        const auto file = scratch.value().path() / "catalogue.json";
        const auto printed =
            start({"-I", script("list_features.py"), source.string(), file.string()}, nullptr);
        if (!printed) return printed.problem();
        const auto text = files::read_all(file);
        const Json all = text ? Json::parse(text.value(), nullptr, false) : Json();
        if (!all.is_object() || !all.contains("features")) return read_error(0, printed.value());
        Catalogue found{.tool = "mitsuba", .version = all.value("version", ""), .features = {}};
        for (const auto& feature : all["features"]) found.features.push_back(feature);
        return found;
    }

    /// Its functions on files. All its other parts belong into a camera, a light, or a material.
    [[nodiscard]] Outcome<Result> call(const Call& call, const Json& feature,
                                       Progress& progress) const override {
        if (feature["kind"] != "function") {
            return Problem{"E-INPUT",
                           std::format("{} is a {}, which Mitsuba uses inside a picture", call.function,
                                       feature["kind"].get<std::string>()),
                           "Name it in a camera or material of the project, under own: mitsuba:"};
        }
        for (const auto& [path, what] :
             {std::pair{call.source, "source"}, std::pair{call.target, "target"}}) {
            if (path.empty())
                return Problem{"E-INPUT", std::format("{} needs a {}", call.function, what),
                               "Give both files"};
        }
        if (!fs::is_regular_file(call.source)) {
            return Problem{"E-NOTFOUND", std::format("There is no file {}", call.source), "Check the name"};
        }
        auto answer = run_order({{"job", call.function},
                                 {"variant", call.values.value("variant", kVariant)},
                                 {"threads", call.values.value("threads", 2)},
                                 {"rays", call.values.value("spp", 0)},
                                 {"seed", call.values.value("seed", 0)},
                                 {"source", fs::absolute(call.source).string()},
                                 {"target", fs::absolute(call.target).string()}},
                                progress);
        if (!answer) return answer.problem();
        return Result{.value = std::move(answer.value()), .warnings = {}};
    }

    /// Gives back what it printed.
    [[nodiscard]] Outcome<std::string> start(const std::vector<std::string>& arguments,
                                             Progress* progress) const {
        const auto path = program();
        if (!path) return path.problem();
        const auto scratch = files::ScratchFolder::make();
        if (!scratch) return scratch.problem();
        std::vector<std::string> command{path.value().string()};
        command.insert(command.end(), arguments.begin(), arguments.end());
        Progress nobody;
        const auto log = scratch.value().path() / "printed.txt";
        const auto run = adapters::run_and_tell(command, scratch.value().path(), log, adapters::kNoLimit, {},
                                                progress != nullptr ? *progress : nobody);
        if (!run) return run.problem();
        const auto printed = files::read_all(log);
        if (!printed) return printed.problem();
        if (run.value().exit_code != 0) return read_error(run.value().exit_code, printed.value());
        return printed;
    }
};

const MitsubaAdapter& adapter() { return static_cast<const MitsubaAdapter&>(*make_adapter()); }

/// Lines of render.py as shares and words, as long as this object lives.
class Translated {
  public:
    explicit Translated(Progress& progress) : progress_(progress), outer_(progress.tell) {
        progress_.tell = [outer = outer_](double, const std::string& line) {
            const Json step = Json::parse(line, nullptr, false);
            if (outer && step.is_object()) outer(step.value("share", -1.0), step.value("text", ""));
        };
    }
    ~Translated() { progress_.tell = outer_; }
    Translated(const Translated&) = delete;
    Translated& operator=(const Translated&) = delete;

  private:
    Progress& progress_;
    decltype(Progress::tell) outer_;
};

std::vector<adapters::MadePicture> made_in(const fs::path& folder) {
    const auto text = files::read_all(folder / "pictures.json");
    const Json list = text ? Json::parse(text.value(), nullptr, false) : Json();
    std::vector<adapters::MadePicture> made;
    if (!list.is_array()) return made;
    for (const auto& one : list) {
        made.push_back({one["name"],
                        one["time_s"].is_null() ? std::nullopt : std::optional(one["time_s"].get<double>()),
                        one["seconds"], one["mean_light"]});
    }
    return made;
}

class MitsubaRenderer : public adapters::Renderer {
  public:
    [[nodiscard]] std::string name() const override { return "mitsuba"; }
    [[nodiscard]] std::string label() const override { return "Mitsuba 3"; }
    [[nodiscard]] Outcome<fs::path> program() const override { return adapter().program(); }
    [[nodiscard]] Outcome<std::string> version() const override { return adapter().version(); }

    [[nodiscard]] std::vector<Misfit> does_not_fit(const pictures::Setup& setup,
                                                   const std::vector<pictures::Look>& looks) const override {
        std::vector<Misfit> found;
        for (auto& problem : check_own(setup, looks)) found.push_back({std::move(problem), true});
        return found;
    }

    [[nodiscard]] Outcome<std::vector<adapters::MadePicture>> render(const adapters::RenderOrder& order,
                                                                     const fs::path& folder,
                                                                     Progress& progress) const override {
        const Json own = order.setup.own.value("mitsuba", Json::object());
        Json job{{"job", "make"},
                 {"folder", folder.string()},
                 {"variant", kVariant},
                 {"threads", order.cores},
                 {"seed", order.setup.seed},
                 {"rays", order.setup.rays},
                 {"exposure", order.setup.exposure},
                 {"clean", order.setup.remove_noise},
                 {"note", order.note}};
        for (const auto& moment : order.moments) {
            job["pictures"].push_back({{"name", moment.name},
                                       {"time_s", moment.time_s ? Json(*moment.time_s) : Json()},
                                       {"scene", convert_scene(order, moment)}});
        }
        const auto answer = run_order(job, progress);
        if (!answer && !progress.stop) return answer.problem();
        return made_in(folder);
    }
};

}  // namespace

std::shared_ptr<const adapters::Adapter> make_adapter() {
    static const auto one = std::make_shared<const MitsubaAdapter>();
    return one;
}

std::shared_ptr<const adapters::Renderer> make_renderer() {
    return std::make_shared<const MitsubaRenderer>();
}

Outcome<Json> run_order(const Json& order, Progress& progress) {
    const auto scratch = files::ScratchFolder::make();
    if (!scratch) return scratch.problem();
    const auto input = scratch.value().path() / "order.json", output = scratch.value().path() / "answer.json";
    if (const auto written = files::write_safely(input, order.dump()); !written) return written.problem();
    const Translated words(progress);
    const auto printed =
        adapter().start({"-I", script("render.py"), input.string(), output.string()}, &progress);
    if (!printed) return printed.problem();
    const auto text = files::read_all(output);
    Json answer = text ? Json::parse(text.value(), nullptr, false) : Json();
    if (!answer.is_object()) return adapter().read_error(0, printed.value());
    if (const auto wrong = answer.find("problem"); wrong != answer.end()) {
        return Problem{(*wrong)["code"], (*wrong)["text"], (*wrong)["fix"]};
    }
    return answer;
}

}  // namespace matrix::mitsuba
