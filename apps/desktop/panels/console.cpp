#include "apps/desktop/panels/console.hpp"

#include <pqPythonShell.h>

#include <QApplication>
#include <QBoxLayout>
#include <QDir>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QTextEdit>
#include <QTimer>

#include "apps/desktop/layout.hpp"
#include "apps/desktop/text.hpp"
#include "apps/desktop/view/paraview_core.hpp"

namespace matrix::desktop {

namespace {

QString as_python(const Json& value) {
    if (value.is_boolean()) return value.get<bool>() ? "True" : "False";
    if (value.is_null()) return "None";
    if (value.is_array() || value.is_object()) {
        QStringList parts;
        for (const auto& [key, one] : value.items()) {
            parts << (value.is_object() ? as_python(key) + ": " + as_python(one) : as_python(one));
        }
        return value.is_object() ? "{" + parts.join(", ") + "}" : "[" + parts.join(", ") + "]";
    }
    return qs(value.dump());
}

}  // namespace

QString show_as_python(const Command& command) {
    const QString inputs = command.inputs.empty() ? QString() : ", " + as_python(command.inputs);
    return "project.execute(" + as_python(command.name) + inputs + ")";
}

QString show_as_python(const CommandInfo& info) {
    Command command{info.name, Json::object()};
    for (const auto& input : info.inputs) {
        if (input.required) command.inputs[input.name] = "...";
    }
    return show_as_python(command);
}

ConsolePanel::ConsolePanel(SessionLink& link, QMainWindow* window, QWidget* parent)
    : QWidget(parent), link_(link), window_(window), watch_([this] { give_turn(); }) {
    auto* column = new QVBoxLayout(this);
    column->setContentsMargins(scaled(8), scaled(8), scaled(8), scaled(8));
    auto* help =
        new QLabel(tr("Python with the open project as `project`, and all of ParaView. Actions of the window "
                      "appear as the line that does the same."));
    help->setProperty("role", "hint");
    help->setWordWrap(true);
    stop_ = new QPushButton(tr("Stop"));
    stop_->setObjectName("stop_script");
    stop_->setToolTip(tr("Ends the lines that run now, as Ctrl+C does in a terminal."));
    stop_->setEnabled(false);
    auto* top = new QHBoxLayout;
    top->addWidget(help, 1);
    top->addWidget(stop_);
    column->addLayout(top);
    connect(stop_, &QPushButton::clicked, this, &ConsolePanel::stop);
    // Else the program could not end while a script runs.
    connect(qApp, &QGuiApplication::lastWindowClosed, this, &ConsolePanel::stop);
    connect(&link_, &SessionLink::acted, this, [this](const QString& python) {
        if (python.isEmpty()) return;
        // As a comment: the window has done it already.
        waiting_ << "# " + python;
        if (shell_) run_waiting();
    });
    connect(&link_, &SessionLink::opened, this, [this] {
        if (shell_ && !busy_) meet_project();
    });
}

void ConsolePanel::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    if (!shell_) start();
}

void ConsolePanel::start() {
    paraview_core::start(window_);
    shell_ = new pqPythonShell;
    shell_->setAccessibleName(tr("Python"));
    layout()->addWidget(shell_);
    static_cast<QVBoxLayout*>(layout())->setStretchFactor(shell_, 1);
    connect(shell_, &pqPythonShell::executing, this, &ConsolePanel::set_busy);
    share_session(&link_.session());
    meet_project();
    run_waiting();
}

void ConsolePanel::set_busy(bool busy) {
    busy_ = busy;
    watch_.set_busy(busy);
    if (busy) return;
    stop_->setEnabled(false);
    if (!shell_->isEnabled()) {
        shell_->setEnabled(true);
        if (had_focus_) shell_->setFocus();
    }
    if (!waiting_.empty()) QTimer::singleShot(0, this, &ConsolePanel::run_waiting);
}

/// Only for lines that take long, so that the shell does not flicker.
void ConsolePanel::give_turn() {
    if (shell_->isEnabled()) {
        had_focus_ = shell_->isAncestorOf(QApplication::focusWidget());
        shell_->setEnabled(false);
        stop_->setEnabled(true);
    }
    QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
}

void ConsolePanel::run_waiting() {
    while (!busy_ && !waiting_.empty()) shell_->executeScript(waiting_.takeFirst());
}

void ConsolePanel::stop() { watch_.stop_script(); }

void ConsolePanel::meet_project() {
    // The package lies beside the program, in the build folder and when installed.
    const QString folder = QDir::cleanPath(QCoreApplication::applicationDirPath() + "/../../python");
    shell_->executeScript(QString(R"(
import sys as _sys
if r'%1' not in _sys.path: _sys.path.insert(0, r'%1')
try:
    import matrix as mx
    project = getattr(mx, 'current', mx._core.shared_session)()
except Exception as _error:
    print('The matrix package is not ready here:', _error)
)")
                              .arg(folder));
}

void ConsolePanel::run(const QString& lines) {
    if (!shell_) start();
    waiting_ << lines;
    run_waiting();
}

QString ConsolePanel::text() const {
    if (!shell_) return {};
    if (const auto* editor = shell_->findChild<QPlainTextEdit*>()) return editor->toPlainText();
    if (const auto* editor = shell_->findChild<QTextEdit*>()) return editor->toPlainText();
    return {};
}

}  // namespace matrix::desktop
