#include "adapters/opencascade/client.hpp"

#include <dlfcn.h>
#include <unistd.h>

#include <format>
#include <nlohmann/json.hpp>

#include "core/files/scratch.hpp"
#include "core/geometry/export/export.hpp"
#include "core/geometry/formats/formats.hpp"
#include "engine/process/process.hpp"

namespace matrix::opencascade {
namespace {

namespace fs = std::filesystem;
using Json = nlohmann::json;

/// The program lies beside our library, or in the bin folder next to it.
Outcome<fs::path> find_worker() {
    Dl_info info{};
    static const char here = 0;
    if (::dladdr(&here, &info) != 0) {
        const auto folder = fs::absolute(info.dli_fname).parent_path();
        for (const auto& place : {folder / "matrix-geometry", folder / ".." / "bin" / "matrix-geometry"}) {
            if (::access(place.c_str(), X_OK) == 0) return place;
        }
    }
    return Problem{"E-MISSING", "matrix-geometry, which reads and writes CAD files, is not there",
                   "Build or install The Matrix again"};
}

/// Runs one job. The answer is a file, because the library prints messages of its own.
Outcome<Json> run(std::vector<std::string> words, const fs::path& folder) {
    const auto worker = find_worker();
    if (!worker) return worker.problem();
    words.insert(words.begin(), worker.value().string());
    constexpr engine::Seconds limit{600};
    const auto done = engine::run_program(words, folder, folder / "log.txt", limit);
    if (!done) return done.problem();
    const auto text = files::read_all(folder / "answer.json");
    auto answer = text ? Json::parse(text.value(), nullptr, false) : Json();
    if (done.value().exit_code != 0 || !answer.is_object()) {
        return Problem{"E-WORKER",
                       std::format("The geometry worker stopped with code {}", done.value().exit_code),
                       "Your files are unchanged. Check the file in a CAD program"};
    }
    if (const auto problem = answer.find("problem"); problem != answer.end()) {
        return Problem{problem->at(0), problem->at(1), problem->at(2)};
    }
    return answer;
}

Outcome<geometry::Imported> read(const fs::path& path, const geometry::ImportOptions& options) {
    const auto scratch = files::ScratchFolder::make();
    if (!scratch) return scratch.problem();
    const auto& folder = scratch.value().path();
    const auto answer = run({"read", fs::absolute(path).string(), options.unit ? options.unit->text : "",
                             std::format("{}", options.fineness_m)},
                            folder);
    if (!answer) return answer.problem();
    geometry::Imported result{.format = answer.value().at("format"),
                              .unit = answer.value().at("unit"),
                              .parts = {},
                              .warnings = {}};
    for (const auto& warning : answer.value().at("warnings")) {
        result.warnings.push_back({warning.at(0), warning.at(1), warning.at(2)});
    }
    for (const auto& part : answer.value().at("parts")) {
        const auto data = files::read_all(folder / std::string(part.at("file")));
        if (!data) return data.problem();
        auto surface = geometry::formats::read_ply(data.value(), part.at("file"));
        if (!surface) return surface.problem();
        result.parts.push_back({.name = part.at("name"), .surface = std::move(surface.value())});
    }
    return result;
}

Outcome<files::Written> write(const fs::path& path, const geometry::Surface& surface,
                              const std::string& name) {
    const auto scratch = files::ScratchFolder::make();
    if (!scratch) return scratch.problem();
    const auto& folder = scratch.value().path();
    if (const auto saved = files::write_safely(folder / "in.ply", geometry::formats::write_ply(surface, ""));
        !saved) {
        return saved.problem();
    }
    const auto answer = run({"write", "in.ply", fs::absolute(path).string(), name}, folder);
    if (!answer) return answer.problem();
    return files::Written{};
}

}  // namespace

geometry::CadTool cad_tool() { return {.read = read, .write = write}; }

}  // namespace matrix::opencascade
