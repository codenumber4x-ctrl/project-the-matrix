#include <QCoreApplication>

#include "apps/desktop/pages/pages.hpp"

namespace matrix::desktop {

namespace {
QString tr(const char* text) { return QCoreApplication::translate("Pages", text); }
}  // namespace

Page mesh_page() {
    Page page;
    page.key = "mesh";
    page.name = tr("Mesh");
    page.group = "Repair and mesh";
    page.kinds = {"mesh"};
    page.actions = {
        {tr("Repair"), "RepairGeometry",
         tr("Finds and closes holes, crossings, and overlaps before meshing.")},
        {tr("Generate mesh"), "GenerateMesh",
         tr("Fills each part with small elements that the solvers need. Runs in the background."), true},
        {tr("Fibres"), "MakeFibres", tr("Finds the direction of the fibres in a muscle.")},
        {tr("Quality"), "CheckFile", tr("Counts elements, and finds those that are too flat.")},
        {tr("Refinement"), "MeshConvergence",
         tr("Repeats a study on finer meshes, to show how much the answer depends on the mesh.")},
    };
    page.empty_title = tr("Start here");
    page.empty_text =
        tr("No mesh yet. A mesh divides each part into small elements, which the solvers need.");
    page.empty_actions = {
        {tr("Generate mesh"), "GenerateMesh", {}, true},
        {tr("Repair geometry first"), "RepairGeometry", {}},
        {tr("Import a finished mesh"), "ImportMesh", {}},
    };
    return page;
}

}  // namespace matrix::desktop
