#include <QCoreApplication>

#include "apps/desktop/pages/pages.hpp"

namespace matrix::desktop {

namespace {
QString tr(const char* text) { return QCoreApplication::translate("Pages", text); }
}  // namespace

Page render_page() {
    Page page;
    page.key = "render";
    page.name = tr("Render");
    page.group = "Pictures with true light";
    page.kinds = {"camera", "picture"};
    page.actions = {
        {tr("Render image"), "RenderImage", tr("Makes one picture with true light."), true},
        {tr("Render film"), "RenderAnimation",
         tr("Makes pictures over the time of a run, or along the path of the camera.")},
        {tr("Camera"), "NewCamera", tr("Adds a camera with light. Its settings are on the right side.")},
        {tr("Light"), "AddLight", tr("Adds a light to a camera.")},
        {tr("Tool settings"), "@tool_parts",
         tr("Every material, light, camera, and method of the renderer.")},
        {tr("Check"), "CheckCamera", tr("Finds what would stop a picture.")},
        {tr("Save as"), "@save_shown_picture", tr("Copies the picture that is shown to another file.")},
    };
    page.empty_title = tr("Start here");
    page.empty_text = tr("A camera holds the place, the lens, the lights, and the look of each part.");
    page.empty_actions = {{tr("Add a camera"), "NewCamera", {}, true, {{"name", "front"}}}};
    return page;
}

}  // namespace matrix::desktop
