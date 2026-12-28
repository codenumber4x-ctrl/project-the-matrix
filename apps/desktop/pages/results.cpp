#include <QCoreApplication>

#include "apps/desktop/pages/pages.hpp"

namespace matrix::desktop {

namespace {
QString tr(const char* text) { return QCoreApplication::translate("Pages", text); }
}  // namespace

Page results_page() {
    Page page;
    page.key = "results";
    page.name = tr("Results");
    page.group = "Results, sound, and pictures";
    page.kinds = {"run"};
    page.actions = {
        {tr("Add filter"), "@filters", tr("Slice, clip, streamlines, and every other ParaView filter."),
         true},
        {tr("Plot"), "Plot", tr("Plots any value over time or along a line.")},
        {tr("Compare"), "CompareRuns", tr("Puts runs and measured data side by side.")},
        {tr("Fit"), "FitParameters", tr("Finds parameter values that match measured data.")},
        {tr("Report"), "MakeReport", tr("Writes a report with pictures, settings, versions, and sources.")},
        {tr("Export table"), "@export_table",
         tr("Saves the values of the chosen filter as CSV, with their units.")},
        {tr("Open a result"), "@open_result", tr("Opens any file that ParaView can read.")},
    };
    page.empty_title = tr("Start here");
    page.empty_text = tr("No finished runs yet. Results appear here when a study has run.");
    page.empty_actions = {
        {tr("Go to Study"), "@page:study", {}, true},
        {tr("Open a result file"), "@open_result", {}},
    };
    return page;
}

}  // namespace matrix::desktop
