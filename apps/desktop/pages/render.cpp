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
    page.group = "Render";
    page.later = true;
    page.empty_title = tr("Later");
    page.empty_text =
        tr("Realistic pictures and films are made here in a later version. Save picture works now.");
    return page;
}

}  // namespace matrix::desktop
