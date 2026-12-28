#include <QCoreApplication>

#include "apps/desktop/pages/pages.hpp"

namespace matrix::desktop {

namespace {
QString tr(const char* text) { return QCoreApplication::translate("Pages", text); }
}  // namespace

Page devices_page() {
    Page page;
    page.key = "devices";
    page.name = tr("Devices");
    page.group = "Devices and nerves";
    page.later = true;
    page.empty_title = tr("Later");
    page.empty_text = tr("Sensors, muscle commands, and circuits are placed here in a later version.");
    return page;
}

}  // namespace matrix::desktop
