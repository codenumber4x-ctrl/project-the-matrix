#include <QCoreApplication>

#include "apps/desktop/pages/pages.hpp"

namespace matrix::desktop {

namespace {
QString tr(const char* text) { return QCoreApplication::translate("Pages", text); }
}  // namespace

Page study_page() {
    Page page;
    page.key = "study";
    page.name = tr("Study");
    page.group = "Studies and runs";
    page.kinds = {"study"};
    page.actions = {
        {tr("New study"), "NewStudy", tr("Says what to calculate, for how long, and with which solver.")},
        {tr("Check"), "CheckStudy",
         tr("Finds everything that would stop or weaken the study before it runs.")},
        {tr("Run"), "RunStudy", tr("Starts the study in the background."), true},
        {tr("Outputs"), "ChooseOutputs", tr("Chooses which values are stored.")},
        {tr("Parameter sweep"), "Sweep", tr("Runs many versions with different values.")},
    };
    page.empty_title = tr("Start here");
    page.empty_text = tr("A study says what to calculate, for how long, and with which solver.");
    page.empty_actions = {
        {tr("New study"), "NewStudy", {}, true},
        {tr("Open an example"), "OpenExample", {}},
    };
    return page;
}

}  // namespace matrix::desktop
