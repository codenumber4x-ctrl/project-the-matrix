// Opens the window and types each line of a file in its Python panel, as a person would.
#include <QVTKOpenGLNativeWidget.h>

#include <QApplication>
#include <QSurfaceFormat>
#include <cstdio>
#include <fstream>
#include <string>

#include "adapters/commands/all_commands.hpp"
#include "apps/desktop/layout.hpp"
#include "apps/desktop/panels/console.hpp"
#include "apps/desktop/view/paraview_core.hpp"
#include "apps/desktop/window.hpp"

namespace {

/// False at the first line that Python refuses.
bool type_lines(matrix::desktop::MainWindow& window, std::istream& lines) {
    window.run_action({{}, "@panel:python"});
    std::string line;
    while (std::getline(lines, line)) {
        window.console()->run(QString::fromStdString(line));
        QCoreApplication::processEvents();
        const QString said = window.console()->text();
        if (said.contains("Traceback") || said.contains("SyntaxError")) {
            std::fprintf(stderr, "%s\n%s\n", line.c_str(), qPrintable(said));
            return false;
        }
    }
    return true;
}

}  // namespace

int main(int argc, char** argv) {
    QSurfaceFormat::setDefaultFormat(QVTKOpenGLNativeWidget::defaultFormat());
    QCoreApplication::setAttribute(Qt::AA_ShareOpenGLContexts);
    QApplication program(argc, argv);
    QApplication::setStyle("Fusion");
    std::ifstream lines(argc > 1 ? argv[1] : "");
    if (!lines) {
        std::fprintf(stderr, "Give a file with lines of Python\n");
        return 2;
    }
    matrix::desktop::set_theme(false, 1.0);
    matrix::add_all_commands();
    bool good = false;
    {
        matrix::Session session("window");
        matrix::desktop::MainWindow window(session);
        window.show();
        good = type_lines(window, lines);
    }
    matrix::desktop::paraview_core::stop();
    return good ? 0 : 1;
}
