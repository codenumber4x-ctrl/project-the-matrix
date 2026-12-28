// The one place, beside its own folder, that knows a tool by name. A new tool is a line in each function that
// fits: one for its features, and one for each job that it can do.
#include "adapters/register.hpp"

#include <mutex>

#include "adapters/contract/mesher.hpp"
#include "adapters/contract/renderer.hpp"
#include "adapters/contract/solver.hpp"
#include "adapters/febio/adapter.hpp"
#include "adapters/febio/study.hpp"
#include "adapters/ftetwild/adapter.hpp"
#include "adapters/mitsuba/adapter.hpp"
#include "adapters/opencascade/client.hpp"
#include "adapters/openfoam/adapter.hpp"
#include "adapters/paraview/filters.hpp"

namespace matrix::adapters {

const std::vector<Tool>& bundled_tools() {
    static const std::vector<Tool> tools{febio::make_adapter(), ftetwild::make_adapter(),
                                         openfoam::make_adapter(), paraview::make_adapter(),
                                         mitsuba::make_adapter()};
    return tools;
}

void register_jobs() {
    static std::once_flag done;
    std::call_once(done, [] {
        geometry::set_cad_tool(opencascade::cad_tool());
        add_mesher(ftetwild::make_mesher());
        add_solver(febio::make_solver());
        add_solver(openfoam::make_solver());
        add_renderer(mitsuba::make_renderer());
    });
}

}  // namespace matrix::adapters
