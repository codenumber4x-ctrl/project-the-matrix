#include "adapters/openfoam/adapter.hpp"

#include <algorithm>
#include <format>

#include "adapters/catalogue/catalogue.hpp"
#include "adapters/openfoam/features.hpp"
#include "adapters/openfoam/run.hpp"
#include "core/files/atomic_write.hpp"
#include "core/files/scratch.hpp"

namespace fs = std::filesystem;

namespace matrix::openfoam {
namespace {

using adapters::Call;
using adapters::Catalogue;

class FoamAdapter : public adapters::Adapter {
  public:
    FoamAdapter()
        : Adapter({.name = "openfoam",
                   .does = "solves air, water, and heat",
                   .program = kFirstProgram,
                   .get = kGet,
                   .window = {},
                   .needed = false}) {}

    [[nodiscard]] Outcome<fs::path> program() const override {
        auto path = Adapter::program();
        if (path) return path;
        auto problem = path.problem();
        problem.fix = std::string("Run: ") + kGet;  // it has an environment of its own
        return problem;
    }

    /// Its programs print it before they do anything.
    [[nodiscard]] Outcome<std::string> version() const override {
        const auto path = program();
        if (!path) return path.problem();
        const auto scratch = files::ScratchFolder::make();
        if (!scratch) return scratch.problem();
        const auto log = scratch.value().path() / "printed.txt";
        const auto run = engine::run_program({path.value().string(), "-help"}, scratch.value().path(), log,
                                             engine::Seconds(60), environment_of(path.value().parent_path()));
        if (!run) return run.problem();
        const auto printed = files::read_all(log);
        if (!printed) return printed.problem();
        constexpr std::string_view mark = "Using: OpenFOAM-";
        const auto at = printed.value().find(mark);
        if (at == std::string::npos) return read_error(run.value().exit_code, printed.value());
        const auto start = at + mark.size();
        return printed.value().substr(start, printed.value().find_first_of(" \n", start) - start);
    }

    [[nodiscard]] Outcome<Catalogue> describe() const override {
        const auto path = program();
        if (!path) return path.problem();
        const auto known = version();
        if (!known) return known.problem();
        const auto scratch = files::ScratchFolder::make();
        if (!scratch) return scratch.problem();
        auto features = ask_features(path.value().parent_path(), scratch.value().path());
        if (!features) return features.problem();
        return Catalogue{
            .tool = "openfoam", .version = known.value(), .features = std::move(features.value())};
    }

    /// Runs one of its programs on a case. Everything else is used inside a case.
    [[nodiscard]] Outcome<Result> call(const Call& call, const Json& feature,
                                       Progress& progress) const override {
        if (feature["kind"] != kinds::kProgram) {
            return Problem{"E-INPUT",
                           std::format("{} is a {}, which OpenFOAM uses inside a case", call.function,
                                       feature["kind"].get<std::string>()),
                           "Name it in a study under openfoam:, with OpenFOAM's own words"};
        }
        std::error_code failed;
        if (call.source.empty() || !fs::is_directory(call.source, failed)) {
            return Problem{"E-INPUT", std::format("{} needs a case", call.function),
                           "Give the folder with system, constant, and 0"};
        }
        const auto path = program();
        if (!path) return path.problem();
        const auto bin = path.value().parent_path();
        std::vector<std::string> words{(bin / feature["name"].get<std::string>()).string(), "-info-switch",
                                       "allowSystemOperations=0"};
        std::string word;
        for (const char c : call.values.value("arguments", std::string()) + " ") {
            if (c != ' ') {
                word += c;
            } else if (!word.empty()) {
                words.push_back(std::exchange(word, {}));
            }
        }
        const auto scratch = files::ScratchFolder::make();
        if (!scratch) return scratch.problem();
        const auto log = scratch.value().path() / "printed.txt";
        const auto done = adapters::run_and_tell(words, fs::absolute(call.source), log, adapters::kNoLimit,
                                                 environment_of(bin), progress);
        if (!done) return done.problem();
        const auto printed = files::read_all(log);
        const std::string text = printed ? printed.value() : "";
        if (done.value().exit_code != 0) return read_error(done.value().exit_code, text);
        constexpr std::size_t kShown = 4000;
        return Result{{{"exit_code", 0},
                       {"seconds", done.value().seconds},
                       {"printed", text.substr(text.size() > kShown ? text.size() - kShown : 0)}},
                      {}};
    }

    [[nodiscard]] Problem read_error(int exit_code, const std::string& printed) const override {
        if (exit_code == 126 || exit_code == 127) return Adapter::read_error(exit_code, printed);
        const auto reason = reason_in(printed);
        return {"E-TOOL",
                std::format("OpenFOAM ended with code {}: {}", exit_code,
                            reason.empty() ? "it gave no reason" : reason),
                "Correct the case"};
    }
};

/// One type that the study names, and the kind that it must be of.
struct Named {
    std::string kind, name, where;
};

void add_types(const Json& block, const std::string& kind, const std::string& where,
               std::vector<Named>& all) {
    if (!block.is_object()) return;
    for (const auto& [name, value] : block.items()) {
        if (value.is_object() && value.contains("type") && value["type"].is_string()) {
            all.push_back({kind, value["type"], where + "." + name});
        }
    }
}

}  // namespace

std::shared_ptr<const adapters::Adapter> make_adapter() {
    static const auto one = std::make_shared<const FoamAdapter>();
    return one;
}

std::vector<Problem> check_words(const validation::Study& study) {
    const auto& setup = *study.setup;
    std::vector<Named> named;
    const auto add_conditions = [&](const auto& list) {
        for (const auto& one : list) {
            add_types(one.tools.value("openfoam", Json::object()), kinds::kCondition, one.name, named);
        }
    };
    add_conditions(setup.conditions);
    for (const auto& step : setup.steps) {
        add_conditions(step.conditions);
        const auto own = step.tools.value("openfoam", Json::object());
        add_types(own.value("constant/fvOptions", Json()), kinds::kSource, "fvOptions", named);
        const auto whirls = own.value("constant/turbulenceProperties", Json());
        if (whirls.is_object() && whirls.contains("RAS") && whirls["RAS"].contains("RASModel")) {
            named.push_back({kinds::kTurbulence, whirls["RAS"]["RASModel"], "RASModel"});
        }
    }
    add_types(setup.outputs.tools.value("openfoam", Json::object()), kinds::kFunction, "outputs", named);
    std::vector<Problem> found;
    if (named.empty()) return found;
    const auto known = adapters::catalogue_of(*make_adapter());
    if (!known) return {known.problem()};
    for (const auto& [kind, name, where] : named) {
        const auto feature = adapters::find_feature(*known.value(), kind + "/" + name);
        if (feature) continue;
        auto problem = feature.problem();
        problem.text = std::format("{}: {}", where, problem.text);
        found.push_back(std::move(problem));
    }
    return found;
}

}  // namespace matrix::openfoam
