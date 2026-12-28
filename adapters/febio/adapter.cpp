#include "adapters/febio/adapter.hpp"

#include <format>

#include "adapters/contract/tools.hpp"
#include "adapters/febio/febio.hpp"
#include "core/files/atomic_write.hpp"
#include "core/files/scratch.hpp"

namespace matrix::febio {
namespace {

namespace fs = std::filesystem;
using adapters::Call;
using adapters::Catalogue;

class FebioAdapter : public adapters::Adapter {
  public:
    FebioAdapter()
        : Adapter({.name = "febio",
                   .does = "solves soft tissue and bone",
                   .program = "febio4",
                   .get = "pixi run -e tools febio",
                   .window = {},
                   .needed = true}) {}

    [[nodiscard]] Outcome<std::string> version() const override {
        const auto path = program();
        if (!path) return path.problem();
        // FEBio ends with 1 here, because it was not asked to solve anything.
        const auto printed = ask({path.value().string(), "-info", "-norun", "-nosplash", "-noconfig"}, 1);
        if (!printed) return printed.problem();
        constexpr std::string_view mark = "FEBio version  = ";
        const auto at = printed.value().find(mark);
        if (at == std::string::npos) return read_error(0, printed.value());
        const auto start = at + mark.size();
        return printed.value().substr(start, printed.value().find_first_of(" \n", start) - start);
    }

    /// Our own small program asks FEBio's libraries. A copy of the user has none beside it, so for that one
    /// the list of the bundled FEBio is used.
    [[nodiscard]] Outcome<Catalogue> describe() const override {
        const auto path = program();
        if (!path) return path.problem();
        for (const auto& bin : {path.value().parent_path(), adapters::tools_folder() / "febio" / "bin"}) {
            if (!fs::exists(bin / "list_features")) continue;
            const auto scratch = files::ScratchFolder::make();
            if (!scratch) return scratch.problem();
            const auto file = scratch.value().path() / "catalogue.json";
            const auto printed = ask({(bin / "list_features").string(), file.string()});
            if (!printed) return printed.problem();
            const auto text = files::read_all(file);
            if (!text) return text.problem();
            const Json all = Json::parse(text.value(), nullptr, false);
            if (!all.is_object() || !all.contains("features")) break;
            Catalogue found{.tool = "febio", .version = all.value("version", ""), .features = {}};
            for (const auto& feature : all["features"]) found.features.push_back(feature);
            return found;
        }
        return Problem{"E-MISSING", "The list of FEBio's features is missing",
                       "Run: pixi run -e tools febio"};
    }

    /// FEBio's functions are its tasks, such as solve and optimize. They work on a .feb file.
    [[nodiscard]] Outcome<Result> call(const Call& call, const Json& feature,
                                       Progress& progress) const override {
        if (feature["kind"] != "task") {
            return Problem{"E-INPUT",
                           std::format("{} is a {}, which FEBio uses inside a model", call.function,
                                       feature["kind"].get<std::string>()),
                           "Name it in a study under raw:, with FEBio's own words"};
        }
        if (call.source.empty()) {
            return Problem{"E-INPUT", std::format("{} needs a model", call.function), "Give a .feb file"};
        }
        const auto source = fs::absolute(call.source);
        if (!fs::is_regular_file(source)) {
            return Problem{"E-NOTFOUND", std::format("There is no file {}", source.string()),
                           "Check the name"};
        }
        // The settings of a task stand in a file of its own, its control file.
        std::vector<std::string> arguments{"-i", source.string(), "-nosplash", "-noconfig",
                                           "-task=" + call.function};
        if (!call.values.empty()) {
            if (!call.values.contains("control") || !call.values["control"].is_string()) {
                return Problem{
                    "E-INPUT",
                    std::format("The task {} reads its settings from a control file", call.function),
                    "Give control=FILE"};
            }
            arguments.push_back(fs::absolute(call.values["control"].get<std::string>()).string());
        }
        return run(arguments, source.parent_path(), adapters::kNoLimit, progress);
    }

    [[nodiscard]] Problem read_error(int exit_code, const std::string& printed) const override {
        if (exit_code == 126 || exit_code == 127) return Adapter::read_error(exit_code, printed);
        return {"E-TOOL", std::format("FEBio ended with code {}: {}", exit_code, message_of(printed)),
                "Correct the model, or read FEBio's log beside it"};
    }

  private:
    [[nodiscard]] Outcome<std::string> ask(const std::vector<std::string>& command, int good_code = 0) const {
        const auto scratch = files::ScratchFolder::make();
        if (!scratch) return scratch.problem();
        const auto log = scratch.value().path() / "printed.txt";
        const auto run = engine::run_program(command, scratch.value().path(), log, engine::Seconds(60));
        if (!run) return run.problem();
        const auto printed = files::read_all(log);
        if (!printed) return printed.problem();
        if (run.value().exit_code != good_code) {
            return read_error(run.value().exit_code, printed.value());
        }
        return printed;
    }
};

}  // namespace

std::shared_ptr<const adapters::Adapter> make_adapter() {
    static const auto one = std::make_shared<const FebioAdapter>();
    return one;
}

}  // namespace matrix::febio
