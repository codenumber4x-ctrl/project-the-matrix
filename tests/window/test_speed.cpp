// How quickly the window answers. Alone in its program, so that no other test runs beside it.
#include <QVTKOpenGLNativeWidget.h>

#include <QApplication>
#include <QElapsedTimer>
#include <QSurfaceFormat>
#include <QTemporaryDir>
#include <algorithm>
#include <atomic>
#include <thread>

#include "adapters/commands/all_commands.hpp"
#include "apps/desktop/layout.hpp"
#include "apps/desktop/pages/outline.hpp"
#include "apps/desktop/view/paraview_core.hpp"
#include "apps/desktop/view/scene_view.hpp"
#include "apps/desktop/window.hpp"
#include "tests/config_folder.hpp"
#include "tests/window/helpers.hpp"

using namespace matrix;
using namespace matrix::desktop;

class SpeedTest : public QObject {
    Q_OBJECT
  private slots:
    /// TST-GUI-103, with work on every core in the place of a solver. A click counts until its answer is
    /// drawn.
    void clicks_are_quick_under_load() {
        const tests::ConfigFolder config;
        const QTemporaryDir folder;
        set_theme(false, 1.0);
        add_all_commands();
        tests::add_test_commands();
        Session session("window");
        MainWindow window(session);
        window.resize(1440, 900);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QVERIFY(session.execute({"NewProject", {{"path", folder.filePath("arm").toStdString()}}}).ok());
        std::filesystem::create_directories(session.folder() / "geometry");
        for (const std::string shape : {"FJ3368", "FJ1478"}) {
            const std::string file = "geometry/" + shape + ".obj";
            std::filesystem::copy_file(tests::body_part_file(shape), session.folder() / file);
            const Json part = {
                {"kind", "part"}, {"name", shape}, {"file", file}, {"settings", {{"units", "mm"}}}};
            QVERIFY(session.execute({"TestAddItem", part}).ok());
        }
        QTRY_VERIFY(window.scene()->drawn() == 2 && !window.scene()->loading());

        std::atomic<bool> stop{false};
        std::vector<std::thread> work;
        for (unsigned i = 0; i < std::max(1U, std::thread::hardware_concurrency()); ++i) {
            work.emplace_back([&stop] {
                volatile double sum = 0;
                while (!stop) sum = sum + 1.0;
            });
        }
        auto* tree = window.outline()->tree();
        std::vector<qint64> times;
        for (int i = 0; i < 100; ++i) {
            const auto rows = tree->findItems(i % 2 == 0 ? "FJ3368" : "FJ1478", Qt::MatchRecursive);
            const QPoint place = tree->visualItemRect(rows.front()).center();
            QElapsedTimer clock;
            clock.start();
            QTest::mouseClick(tree->viewport(), Qt::LeftButton, {}, place);
            for (int turn = 0; turn < 3; ++turn) QCoreApplication::processEvents();
            times.push_back(clock.elapsed());
        }
        stop = true;
        for (auto& thread : work) thread.join();
        std::sort(times.begin(), times.end());
        qInfo("Delay of a click: half below %lld ms, 95 %% below %lld ms, longest %lld ms", times[50],
              times[95], times[99]);
        QVERIFY(times[95] < 100);
    }
};

int main(int argc, char** argv) {
    QSurfaceFormat::setDefaultFormat(QVTKOpenGLNativeWidget::defaultFormat());
    QCoreApplication::setAttribute(Qt::AA_ShareOpenGLContexts);
    QApplication program(argc, argv);
    QApplication::setStyle("Fusion");
    SpeedTest tests;
    const int answer = QTest::qExec(&tests, argc, argv);
    paraview_core::stop();
    return answer;
}

#include "test_speed.moc"
