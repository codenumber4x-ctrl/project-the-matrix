#include <QCoreApplication>

#include "apps/desktop/pages/pages.hpp"

namespace matrix::desktop {

namespace {
QString tr(const char* text) { return QCoreApplication::translate("Pages", text); }
}  // namespace

Page world_page() {
    Page page;
    page.key = "world";
    page.name = tr("World");
    page.group = "World";
    page.later = true;
    page.empty_title = tr("Later");
    page.empty_text =
        tr("Here the robot will step through a room or a street, and you see, hear, and feel what it does.");
    return page;
}

}  // namespace matrix::desktop
