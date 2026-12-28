#include <QCoreApplication>

#include "apps/desktop/pages/pages.hpp"

namespace matrix::desktop {

namespace {
QString tr(const char* text) { return QCoreApplication::translate("Pages", text); }
}  // namespace

Page build_page() {
    Page page;
    page.key = "build";
    page.name = tr("Build");
    page.group = "Shapes, robots, and environments";
    page.kinds = {"part"};
    page.actions = {
        {tr("Import"), "ImportFile",
         tr("Brings in shapes from STL, OBJ, or STEP. The original is never changed."), true},
        {tr("Add part"), "AddShape", tr("Adds a simple shape, such as a box or a tube.")},
        {tr("Joint"), "AddJoint", tr("Connects two parts so that they can move against each other.")},
        {tr("Material"), "SetMaterial", tr("Chooses what the selected parts are made of.")},
        {tr("Environment"), "ImportEnvironment", tr("Loads a room or street around the body.")},
    };
    page.empty_title = tr("Start here");
    page.empty_text = tr("This project has no parts yet. Import a file, or open a finished example.");
    page.empty_actions = {
        {tr("Import a file"), "ImportFile", {}, true},
        {tr("Add a simple shape"), "AddShape", {}},
        {tr("Open an example"), "OpenExample", {}},
    };
    return page;
}

}  // namespace matrix::desktop
