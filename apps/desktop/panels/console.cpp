#include "apps/desktop/panels/console.hpp"

#include <pqPythonShell.h>

#include <QCoreApplication>
#include <QDir>
#include <QLabel>
#include <QPlainTextEdit>
#include <QRegularExpression>
#include <QTextEdit>
#include <QVBoxLayout>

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

ConsolePanel::ConsolePanel(SessionLink& link, QMainWindow* window, QWidget* parent)
    : QWidget(parent), link_(link), window_(window) {
    auto* column = new QVBoxLayout(this);
    column->setContentsMargins(scaled(8), scaled(8), scaled(8), scaled(8));
    auto* help = new QLabel(tr("Python with the open project as `project`, and all of ParaView. Actions of the window "
                               "appear as the line that does the same."));
    help->setProperty("role", "hint");
    help->setWordWrap(true);
    column->addWidget(help);
    connect(&link_, &SessionLink::acted, this, [this](const QString& python) {
        if (python.isEmpty()) return;
        // As a comment: the window has done it already.
        if (shell_) {
            shell_->executeScript("# " + python);
        } else {
            waiting_ << "# " + python;
        }
    });
    connect(&link_, &SessionLink::opened, this, [this] {
        if (shell_) meet_project();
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
    // The shell writes what it runs in this colour, which must be readable on both themes.
    QPalette palette = shell_->palette();
    palette.setColor(QPalette::Highlight, colours().accent);
    palette.setColor(QPalette::Link, colours().accent);
    shell_->setPalette(palette);
    layout()->addWidget(shell_);
    static_cast<QVBoxLayout*>(layout())->setStretchFactor(shell_, 1);
    share_session(&link_.session());
    meet_project();
    for (const auto& line : waiting_) shell_->executeScript(line);
    waiting_.clear();
}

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
    shell_->executeScript(lines);
}

QString ConsolePanel::text() const {
    if (!shell_) return {};
    if (const auto* editor = shell_->findChild<QPlainTextEdit*>()) return editor->toPlainText();
    if (const auto* editor = shell_->findChild<QTextEdit*>()) return editor->toPlainText();
    return {};
}

}  // namespace matrix::desktop
