#include "apps/desktop/panels/log.hpp"

#include <QTime>

#include "apps/desktop/text.hpp"

namespace matrix::desktop {

LogPanel::LogPanel(SessionLink& link, QWidget* parent) : QPlainTextEdit(parent) {
    setObjectName("log");
    setAccessibleName(tr("Log"));
    setProperty("role", "code");
    setReadOnly(true);
    setTabChangesFocus(true);
    setMaximumBlockCount(5000);
    connect(&link, &SessionLink::acted, this, [this](const QString& python, const QString& label) {
        add(tr("done"), label + "    " + python);
    });
    connect(&link, &SessionLink::failed, this, [this](const QString& label, const Problem& problem) {
        add(tr("failed"),
            label + ": " + qs(problem.text) + " [" + qs(problem.code) + "]. " + qs(problem.fix));
    });
    connect(&link, &SessionLink::warned, this, [this](const QString& label, const Problem& problem) {
        add(tr("check"), label + ": " + qs(problem.text) + ". " + qs(problem.fix));
    });
    connect(&link, &SessionLink::reported, this, [this](const QString& label, const Json& value) {
        if (!value.empty()) add(tr("answer"), label + ":\n" + qs(value.dump(2)).left(20000));
    });
}

void LogPanel::add(const QString& level, const QString& text) {
    appendPlainText(QTime::currentTime().toString("HH:mm:ss") + "  " + level.leftJustified(7) + text);
}

}  // namespace matrix::desktop
