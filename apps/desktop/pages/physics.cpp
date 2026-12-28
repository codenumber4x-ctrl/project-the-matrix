#include <QCoreApplication>

#include "apps/desktop/pages/pages.hpp"

namespace matrix::desktop {

namespace {
QString tr(const char* text) { return QCoreApplication::translate("Pages", text); }
}  // namespace

Page physics_page() {
    Page page;
    page.key = "physics";
    page.name = tr("Physics");
    page.group = "Physics and materials";
    page.kinds = {"study"};
    page.actions = {
        {tr("Name region"), "NameRegion",
         tr("Names the faces that were picked in the 3D view, or found by a rule.")},
        {tr("Add physics"), "AddPhysics", tr("Turns on a kind of physics for the selected part."), true},
        {tr("Hold"), "AddCondition", tr("Fixes a surface in place."), false, {{"kind", "hold"}}},
        {tr("Load"), "AddCondition", tr("Adds a force, pressure, or weight."), false, {{"kind", "load"}}},
        {tr("Contact"), "AddContact", tr("Sets how two surfaces press and slide.")},
        {tr("Material"), "SetMaterial", tr("Chooses what the selected parts are made of.")},
        {tr("Equation"), "WriteEquation", tr("Opens the editor for your own PDEs and ODEs.")},
    };
    page.empty_title = tr("Start here");
    page.empty_text =
        tr("No physics is set. Holds, loads, and materials belong to a study, so make a study first.");
    page.empty_actions = {
        {tr("New study"), "NewStudy", {}, true},
        {tr("Choose a material"), "SetMaterial", {}},
    };
    return page;
}

}  // namespace matrix::desktop
