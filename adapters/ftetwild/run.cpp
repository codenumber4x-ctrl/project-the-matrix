#include "adapters/ftetwild/run.hpp"

#include <format>

#include "core/files/scratch.hpp"
#include "core/geometry/import/surface.hpp"
#include "core/geometry/mesh/quality.hpp"
#include "core/geometry/mesh/store.hpp"
#include "core/geometry/repair/find.hpp"

namespace matrix::ftetwild {

Outcome<geometry::Mesh> mesh(const geometry::Surface& surface, const Options& options) {
    const auto program = engine::find_tool("ftetwild", "FloatTetwild_bin");
    if (!program) return program.problem();
    if (surface.triangles.empty()) return Problem{"E-SHAPE", "The shape has no triangles", "Import it again"};
    if (!(options.size_m > 0.0 && options.max_move_m > 0.0)) {
        return Problem{"E-INPUT", "Element size and allowed movement must be above zero",
                       "Give both as lengths"};
    }
    const auto report = geometry::find_problems(surface);
    const double diagonal = geometry::length(report.high - report.low);

    // It always leaves an extra file in the folder it runs in, so it gets one of its own.
    const auto scratch = files::ScratchFolder::make();
    if (!scratch) return scratch.problem();
    const auto& folder = scratch.value().path();
    if (const auto written = geometry::write_surface(folder / "in.stl", surface); !written) {
        return written.problem();
    }
    // --manifold-surface: no two parts of the solid hang together by a single edge, which would act as a
    // hinge.
    const auto run = engine::run_program(
        {program.value().string(), "-i", "in.stl", "-o", "out.msh", "--lr",
         std::format("{}", options.size_m / diagonal), "--epsr",
         std::format("{}", options.max_move_m / diagonal), "--no-binary", "--no-color", "--manifold-surface",
         "--level", "3", "--max-threads", std::to_string(options.threads)},
        folder, folder / "log.txt", options.limit);
    if (!run) return run.problem();
    if (run.value().exit_code != 0) {
        return Problem{"E-MESH", std::format("fTetWild stopped with code {}", run.value().exit_code),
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

}  // namespace matrix::ftetwild
