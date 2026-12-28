#include <QVTKOpenGLNativeWidget.h>

#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QElapsedTimer>
#include <QSurfaceFormat>
#include <QTimer>
#include <cstdio>
#include <cstdlib>

#include "adapters/commands/all_commands.hpp"
#include "apps/desktop/layout.hpp"
#include "apps/desktop/pages/pages.hpp"
#include "apps/desktop/view/paraview_core.hpp"
#include "apps/desktop/window.hpp"

namespace {

constexpr int kMistake = 2;

int refuse(const char* text) {
    std::fprintf(stderr, "%s\n", text);
    return kMistake;
}

/// The 3D view draws through X11. Under WSL2 and Wayland, XWayland gives it.
bool choose_screen() {
    if (qEnvironmentVariableIsSet("QT_QPA_PLATFORM")) return true;
    if (qEnvironmentVariableIsEmpty("DISPLAY")) return false;
    qputenv("QT_QPA_PLATFORM", "xcb");
    return true;
}

/// Waits until nothing loads any more, saves the picture, and ends.
void take_picture(matrix::desktop::MainWindow& window, const QString& file, bool zoom) {
    constexpr int kLongest = 120'000;  // ms
    auto* clock = new QElapsedTimer;
    clock->start();
    auto* timer = new QTimer(&window);
    QObject::connect(timer, &QTimer::timeout, &window, [&window, timer, clock, file, zoom] {
        if (!window.settled() && clock->elapsed() < kLongest) return;
        timer->stop();
        if (zoom) window.run_action({{}, "@fit"});
        QTimer::singleShot(400, &window, [&window, file] {
            const bool good = window.save_window_picture(file);
            if (!good) std::fprintf(stderr, "%s cannot be written. Choose another folder\n", qPrintable(file));
            QCoreApplication::exit(good ? 0 : kMistake);
        });
    });
    timer->start(200);
}

}  // namespace

int main(int argc, char** argv) {
    const bool only_text = argc > 1 && (std::string(argv[1]) == "--help" || std::string(argv[1]) == "--version");
    if (only_text) qputenv("QT_QPA_PLATFORM", "offscreen");
    if (!choose_screen()) {
        return refuse(
            "There is no screen, so the window cannot open. Use the command line: matrix --help. Or start the window "
            "with: xvfb-run matrix-window --picture FILE");
    }
    // Before the program starts, so that every 3D view shares it.
    QSurfaceFormat::setDefaultFormat(QVTKOpenGLNativeWidget::defaultFormat());
    QCoreApplication::setAttribute(Qt::AA_ShareOpenGLContexts);
    QApplication program(argc, argv);
    QCoreApplication::setOrganizationName("the-matrix");
    QCoreApplication::setApplicationName("matrix-window");
    QCoreApplication::setApplicationVersion("0.0.1");
    QApplication::setStyle("Fusion");

    QCommandLineParser parser;
    parser.setApplicationDescription("The window of The Matrix. Without a project, it shows the start screen.");
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addPositionalArgument("project", "Folder of a project.", "[PROJECT]");
    parser.addOptions({{"picture", "Saves a picture of the window as FILE, and ends.", "FILE"},
                       {"page", "Opens the page NAME: build, mesh, physics, study, or results.", "NAME"},
                       {"size", "Size of the window in pixels, such as 1440x900.", "WxH"},
                       {"theme", "dark or light, for this start.", "NAME"},
                       {"text", "Size of the text in percent, from 100 to 200, for this start.", "PERCENT"},
                       {"select", "Selects items by ID or name.", "ITEM"},
                       {"zoom", "Moves the view to the selected items."},
                       {"panel", "Shows the lower panel NAME: problems, jobs, plots, python, log, or history.", "NAME"},
                       {"result", "Opens a file with results.", "FILE"}});
    parser.process(program);

    using matrix::desktop::window_settings;
    const QString theme = parser.value("theme");
    const QString page = parser.value("page");
    if (!theme.isEmpty() && theme != "light" && theme != "dark") return refuse("--theme is dark or light");
    if (!page.isEmpty() && matrix::desktop::page_number(page) < 0) {
        return refuse("There is no such page. Choose build, mesh, physics, study, or results");
    }
    QSize size;
    if (parser.isSet("size")) {
        const QStringList sides = parser.value("size").split('x');
        size = QSize(sides.value(0).toInt(), sides.value(1).toInt());
        if (size.width() < 1 || size.height() < 1) return refuse("--size is written like 1440x900");
    }
    const bool light = theme.isEmpty() ? window_settings().value("light", false).toBool() : theme == "light";
    const double text = parser.isSet("text") ? parser.value("text").toDouble() / 100
                                             : window_settings().value("text_scale", 1.0).toDouble();
    matrix::desktop::set_theme(light, text);

    matrix::add_all_commands();
    matrix::Session session("window");
    int answer = 0;
    {
        matrix::desktop::MainWindow window(session);
        if (parser.isSet("picture") && !size.isValid()) size = QSize(1440, 900);
        if (size.isValid()) window.resize(size);
        if (!parser.positionalArguments().isEmpty()) {
            window.open_project_window(QDir(parser.positionalArguments().first()).absolutePath());
        }
        window.show();
        // The project answers through the event loop, so the page follows after it.
        QTimer::singleShot(0, &window, [&] {
            if (!page.isEmpty()) window.open_page(page);
            QStringList ids;
            for (const auto& name : parser.values("select")) {
                if (const auto item = session.find(name.toStdString())) {
                    ids << QString::fromStdString(item.value().id);
                }
            }
            if (!ids.isEmpty()) window.selection().set(ids);
            if (parser.isSet("result")) window.open_result(parser.value("result"));
            if (parser.isSet("panel")) window.run_action({{}, "@panel:" + parser.value("panel")});
            if (parser.isSet("picture")) take_picture(window, parser.value("picture"), parser.isSet("zoom"));
        });
        answer = QApplication::exec();
    }
    matrix::desktop::paraview_core::stop();
    return answer;
}
