#include "adapters/ftetwild/run.hpp"

#include <algorithm>
#include <format>

#include "core/files/scratch.hpp"
#include "core/geometry/import/surface.hpp"
#include "core/geometry/mesh/quality.hpp"
#include "core/geometry/mesh/store.hpp"
#include "core/geometry/repair/find.hpp"

namespace matrix::ftetwild {
namespace {

using Settings = std::vector<geometry::MesherSetting>;

/// All that "FloatTetwild_bin --help" lists, except those in kOurs.
const Settings& settings() {
    static const Settings list{
        {"stop-energy", "number", "", "Stops when the worst element is better than this. 3 is a regular one"},
        {"max-its", "whole", "", "Largest number of rounds"},
        {"coarsen", "flag", "false", "Makes elements as large as the allowed change permits"},
        {"manifold-surface", "flag", "true",
         "No two parts of the solid hang together by a single edge, which would act as a hinge"},
        {"skip-simplify", "flag", "false", "Keeps every triangle of the shape at the start"},
        {"smooth-open-boundary", "flag", "false", "Smooths the rims of an open shape"},
        {"disable-filtering", "flag", "false", "Keeps the elements outside of the shape too"},
        {"use-floodfill", "flag", "false", "Finds the inside by filling from outside"},
        {"use-general-wn", "flag", "false", "Finds the inside by how often the skin goes around a place"},
        {"use-input-for-wn", "flag", "false", "Uses the shape as it came to find the inside"},
        {"bg-mesh", "path", "", "A Gmsh file, in metres, that says the size of elements at each place"},
        {"tag", "path", "", "A file that says to which shape each triangle belongs, for op"},
        {"op", "choice", "", "With tag: 0 joins, 1 keeps the common part, 2 cuts"},
        {"csg", "path", "", "A file with a tree of shapes to join and cut"},
        {"level", "whole", "3", "How much it says: 0 is all, 6 is nothing"},
        {"stage", "whole", "", "For its makers"},
        {"stop-p", "whole", "", "For its makers"},
        {"not-sort-input", "flag", "false", "For its makers"},
        {"correct-surface-orientation", "flag", "false", "For its makers"},
        {"use-old-energy", "flag", "false", "For its makers"},
        {"envelope-log", "path", "", "For its makers: a file for its notes about the allowed change"},
        {"export-raw", "flag", "false",
         "For its makers. The extra file is deleted with the temporary folder"},
    };
    return list;
}

/// The platform gives these itself.
constexpr std::pair<std::string_view, std::string_view> kOurs[] = {
    {"lr", "Give the size of elements instead"},
    {"la", "Give the size of elements instead"},
    {"epsr", "Give the largest change instead"},
    {"max-threads", "Give the number of cores instead"},
    {"input", "Give the shape instead"},
    {"output", "Give the target instead"},
    {"no-binary", "The platform reads the text form"},
    {"no-color", "The platform reads the text form"},
    {"log", "Its messages are shown if it fails"},
    {"is-quiet", "Use level 6 instead"},
    {"postfix", "Give the target instead"},
};

/// The words for the command line, with our standards where nothing was said.
Outcome<std::vector<std::string>> words_for(std::map<std::string, std::string> own) {
    std::vector<std::string> words;
    for (const auto& setting : settings()) {
        const auto given = own.extract(setting.name);
        const auto value = given.empty() ? setting.standard : given.mapped();
        if (value.empty()) continue;
        if (setting.kind == "flag") {
            if (value != "true" && value != "false") {
                return Problem{"E-INPUT", std::format("{} is {}", setting.name, value), "Use true or false"};
            }
            if (value == "true") words.push_back("--" + setting.name);
            continue;
        }
        words.push_back("--" + setting.name);
        // It runs in a folder of its own.
        words.push_back(setting.kind == "path" ? std::filesystem::absolute(value).string() : value);
    }
    if (own.empty()) return words;
    const auto& name = own.begin()->first;
    const auto* ours = std::ranges::find(kOurs, name, &std::pair<std::string_view, std::string_view>::first);
    if (ours != std::end(kOurs)) {
        return Problem{"E-INPUT", std::format("fTetWild's setting {} is set by the platform", name),
                       std::string(ours->second)};
    }
    std::string names;
    for (const auto& setting : settings()) names += (names.empty() ? "" : ", ") + setting.name;
    return Problem{"E-INPUT", std::format("fTetWild has no setting {}", name), "Use one of: " + names};
}

/// The end of its messages, which says why it stopped.
std::string last_words(const std::filesystem::path& log) {
    const auto text = files::read_all(log);
    if (!text) return {};
    std::string_view all = text.value();
    const auto trim = [&] {
        while (!all.empty() && std::isspace(static_cast<unsigned char>(all.back())) != 0)
            all.remove_suffix(1);
    };
    trim();
    // After a wrong setting, the reason is the line before this one.
    constexpr std::string_view hint = "Run with --help for more information.";
    if (all.ends_with(hint)) all.remove_suffix(hint.size());
    trim();
    const auto line = all.substr(all.find_last_of('\n') + 1);
    return line.empty() ? "" : std::format(": {}", line.substr(0, 200));
}

}  // namespace

Outcome<geometry::Mesh> mesh(const geometry::Surface& surface, const Options& options) {
    const auto program = engine::find_tool("ftetwild", "FloatTetwild_bin");
    if (!program) return program.problem();
    if (surface.triangles.empty()) return Problem{"E-SHAPE", "The shape has no triangles", "Import it again"};
    if (!(options.size_m > 0.0 && options.max_move_m > 0.0)) {
        return Problem{"E-INPUT", "Element size and allowed movement must be above zero",
                       "Give both as lengths"};
    }
    const auto words = words_for(options.own);
    if (!words) return words.problem();
    const auto report = geometry::find_problems(surface);
    const double diagonal = geometry::length(report.high - report.low);

    // It always leaves an extra file in the folder it runs in, so it gets one of its own.
    const auto scratch = files::ScratchFolder::make();
    if (!scratch) return scratch.problem();
    const auto& folder = scratch.value().path();
    if (const auto written = geometry::write_surface(folder / "in.stl", surface); !written) {
        return written.problem();
    }
    std::vector<std::string> command{program.value().string(),
                                     "-i",
                                     "in.stl",
                                     "-o",
                                     "out.msh",
                                     "--lr",
                                     std::format("{}", options.size_m / diagonal),
                                     "--epsr",
                                     std::format("{}", options.max_move_m / diagonal),
                                     "--no-binary",
                                     "--no-color",
                                     "--max-threads",
                                     std::to_string(options.threads)};
    command.insert(command.end(), words.value().begin(), words.value().end());
    const auto run =
        engine::run_program(command, folder, folder / "log.txt", options.limit, {}, options.stop);
    if (!run) return run.problem();
    if (run.value().exit_code != 0) {
        return Problem{"E-MESH",
                       std::format("fTetWild stopped with code {}{}", run.value().exit_code,
                                   last_words(folder / "log.txt")),
                       "Repair the shape, or use a larger element size"};
    }
    auto result = geometry::read_msh(folder / "out.msh");
    if (!result) return result;
    if (const auto bad = geometry::check_quality(result.value()).inverted; !bad.empty()) {
        return Problem{
            "E-MESH",
            std::format("{} elements are inside out, the first is number {}", bad.size(), bad[0] + 1),
            "Use a smaller element size, or another mesher"};
    }
    return result;
}

geometry::MesherInfo info() {
    return {"ftetwild", "fTetWild", settings(),
            [](const geometry::Surface& surface, const geometry::MeshOptions& options) {
                return mesh(surface, {.size_m = options.size_m,
                                      .max_move_m = options.max_change_m,
                                      .limit = engine::Seconds(options.limit_s),
                                      .threads = options.cores,
                                      .own = options.own,
                                      .stop = options.stop});
            }};
}

}  // namespace matrix::ftetwild
