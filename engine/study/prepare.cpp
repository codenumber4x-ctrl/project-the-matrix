#include "engine/study/prepare.hpp"

#include <algorithm>
#include <ctime>
#include <format>

#include "adapters/contract/mesher.hpp"
#include "adapters/contract/tool_settings.hpp"
#include "core/files/atomic_write.hpp"
#include "core/geometry/repair/find.hpp"
#include "engine/jobs/lines.hpp"
#include "engine/study/check.hpp"
#include "engine/study/shape.hpp"

namespace fs = std::filesystem;

namespace matrix::engine {
namespace {

using validation::Mistake;
using validation::Study;

/// What the order says wins over the study.
std::optional<Problem> apply(const links::StudyOrder& order, Study& study,
                             std::vector<std::string>& from_command) {
    if (order.cores > 0) {
        study.cores = std::min(order.cores, validation::cores_here());
        from_command.emplace_back("resources.cores");
    }
    if (!order.mesh.empty()) {
        study.mesh_file = fs::absolute(order.mesh);
        std::error_code ignored;
        if (!fs::is_regular_file(study.mesh_file, ignored)) {
            return Problem{"E-NOTFOUND", std::format("There is no file {}", order.mesh.string()),
                           "Make it with: matrix mesh SHAPE -o MESH.msh"};
        }
        study.size_m = study.max_change_m = 0.0;
        from_command.emplace_back("mesh.file");
    }
    if (order.allow_holes && !study.allow_holes) {
        study.allow_holes = true;
        from_command.emplace_back("mesh.allow_holes");
    }
    return std::nullopt;
}

/// Decision 0025. A mesher fills a shape with holes without complaint, and the result can look right and be
/// wrong.
std::optional<Problem> refuse_holes(const Study& study) {
    if (study.setup) return std::nullopt;  // its meshes are finished
    const auto shape = read_shape(study);
    if (!shape) return shape.problem();
    const auto holes = geometry::find_problems(shape.value()).open_edges;
    if (holes == 0 || study.allow_holes) return std::nullopt;
    return Problem{"E-SHAPE", std::format("The shape of {} has holes, with {} open edges", study.part, holes),
                   "Repair the shape. To run all the same, write allow_holes: true under mesh"};
}

fs::path wanted_folder(const fs::path& asked, const Study& study) {
    if (!asked.empty()) return fs::absolute(asked.has_filename() ? asked : asked.parent_path());
    const std::time_t now = std::time(nullptr);
    std::tm local{};
    ::localtime_r(&now, &local);
    char text[32];
    std::strftime(text, sizeof text, "%Y%m%d-%H%M%S", &local);
    return fs::absolute("runs") / std::format("{}-{}", study.name, text);
}

/// Also when both paths go through links.
bool lies_beside(const fs::path& folder, const fs::path& shape) {
    std::error_code ignored;
    const auto place = fs::weakly_canonical(shape, ignored).parent_path();
    const auto real = fs::weakly_canonical(folder, ignored);
    return std::ranges::mismatch(place, real).in1 == place.end();
}

/// A new folder, away from the original shape. Old results are never replaced.
Outcome<fs::path> create_run(const fs::path& asked, const Study& study) {
    const auto folder = wanted_folder(asked, study);
    bool beside = !study.shape.empty() && lies_beside(folder, study.shape);
    if (study.setup) {
        beside = std::ranges::any_of(study.setup->parts,
                                     [&](const auto& part) { return lies_beside(folder, part.shape); });
    }
    if (beside) {
        return Problem{"E-INPUT", std::format("{} lies in the folder of the original shape", folder.string()),
                       "Choose another folder"};
    }
    std::error_code failed;
    fs::create_directories(folder, failed);
    const fs::directory_iterator inside =
        failed ? fs::directory_iterator() : fs::directory_iterator(folder, failed);
    if (failed) {
        return Problem{"E-DISK", std::format("{} cannot be made: {}", folder.string(), failed.message()),
                       "Choose another folder"};
    }
    if (inside != fs::directory_iterator()) {
        return Problem{"E-INPUT", std::format("{} is not empty", folder.string()),
                       "Choose a new folder. Results are never replaced"};
    }
    return folder;
}

Outcome<Json> versions_for(const Study& study, const adapters::Solver& solver) {
    Json versions = Json::object();
    const auto add = [&](const adapters::JobTool& tool) -> std::optional<Problem> {
        const auto version = adapters::version_of(tool);
        if (!version) return version.problem();
        versions[tool.name()] = version.value();
        return std::nullopt;
    };
    if (study.mesh_file.empty() && !study.setup && !solver.abilities().makes_own_mesh) {
        const auto mesher = adapters::find_mesher(study.mesher);
        if (!mesher) return mesher.problem();
        if (auto problem = add(*mesher.value())) return *problem;
    }
    if (auto problem = add(solver)) return *problem;
    return versions;
}

Problem has_mistakes(const fs::path& file, std::size_t count) {
    return {"E-CHECK", std::format("{} has {} mistake{}", file.string(), count, count > 1 ? "s" : ""),
            "Correct the marked fields"};
}

/// All but the folder.
Outcome<Prepared> check_order(const links::StudyOrder& order, std::vector<Mistake>& mistakes) {
    auto reading = validation::read_study(order.study, order.project);
    if (!reading) return reading.problem();
    std::ranges::copy_if(reading.value().problems, std::back_inserter(mistakes), &Mistake::stops);
    if (!mistakes.empty()) return has_mistakes(order.study, mistakes.size());

    Prepared prepared{.study_file = fs::absolute(order.study),
                      .text = {},
                      .reading = std::move(reading.value()),
                      .project = order.project.folder,
                      .folder = {}};
    prepared.order = order;
    auto& study = prepared.reading.study;
    if (auto problem = apply(order, study, prepared.from_command)) return *problem;
    if (auto problem = refuse_holes(study)) return *problem;
    if (const auto found = check_solver(study, wanted_folder(order.folder, study)); !found.empty()) {
        return Problem(found.front());
    }
    const auto solver = adapters::find_solver(study.solver);
    if (!solver) return solver.problem();
    prepared.solver = solver.value();
    if (!prepared.project.empty()) {
        const auto settings = adapters::read_tool_settings(prepared.project);
        if (!settings) return settings.problem();
        prepared.solver_settings = settings.value().value(study.solver, Json::object());
    }
    auto versions = versions_for(study, *prepared.solver);
    if (!versions) return versions.problem();
    prepared.versions = std::move(versions.value());
    auto text = files::read_all(order.study);
    if (!text) return text.problem();
    prepared.text = std::move(text.value());
    return prepared;
}

Problem cannot_go_on(const std::string& why) {
    return {"E-CHECKPOINT", why,
            "Run the study again. To be able to go on later, write save: under its step"};
}

Outcome<GoOn> read_go_on(const fs::path& folder) {
    const auto text = files::read_all(folder / GoOn::kFile);
    if (!text) return cannot_go_on(std::format("{} holds no moment to go on from", folder.string()));
    try {
        const auto notes = Json::parse(text.value());
        return GoOn{order_from_json(notes.at("order")).study, notes.at("solver_files"), notes.at("mesh")};
    } catch (const Json::exception&) {
        return cannot_go_on(std::format("{} is damaged", (folder / GoOn::kFile).string()));
    }
}

}  // namespace

Outcome<Prepared> prepare(const links::StudyOrder& order, std::vector<Mistake>& mistakes) {
    auto prepared = check_order(order, mistakes);
    if (!prepared) return prepared;
    auto folder = create_run(order.folder, prepared.value().reading.study);
    if (!folder) return folder.problem();
    prepared.value().folder = std::move(folder.value());
    return prepared;
}

std::optional<Problem> write_go_on(const GoOn& notes, const fs::path& folder) {
    auto order = notes.order;
    order.study = fs::absolute(order.study);
    if (!order.mesh.empty()) order.mesh = fs::absolute(order.mesh);
    const Json all{{"order", as_json(Order{"go on", order})},
                   {"solver_files", notes.solver_files},
                   {"mesh", notes.mesh}};
    const auto written = files::write_safely(folder / GoOn::kFile,
                                             all.dump(2, ' ', false, Json::error_handler_t::replace) + "\n");
    return written ? std::nullopt : std::optional(written.problem());
}

Outcome<Prepared> prepare_to_go_on(const fs::path& folder, std::vector<Mistake>& mistakes) {
    std::error_code ignored;
    if (fs::exists(folder / "summary.json", ignored)) {
        return Problem{"E-INPUT", "The run is finished", "Only a run that did not reach its end can go on"};
    }
    auto notes = read_go_on(folder);
    if (!notes) return notes.problem();
    auto prepared = check_order(notes.value().order, mistakes);
    if (!prepared) return prepared;
    const auto before = files::read_all(folder / "study.yaml");
    if (!before || before.value() != prepared.value().text) {
        return cannot_go_on("The study was changed since this run");
    }
    prepared.value().folder = folder;
    prepared.value().go_on = std::move(notes.value());
    return prepared;
}

}  // namespace matrix::engine
