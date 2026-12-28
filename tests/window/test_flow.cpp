// A flow from a new project to its pictures, with the same commands as in the other interfaces.
#include <QVTKOpenGLNativeWidget.h>

#include <QApplication>
#include <QSurfaceFormat>
#include <QTemporaryDir>

#include "adapters/commands/all_commands.hpp"
#include "apps/desktop/layout.hpp"
#include "apps/desktop/view/paraview_core.hpp"
#include "apps/desktop/view/results_view.hpp"
#include "apps/desktop/window.hpp"
#include "tests/config_folder.hpp"
#include "tests/engine_folder.hpp"
#include "tests/window/helpers.hpp"

using namespace matrix;
using namespace matrix::desktop;

class FlowTest : public QObject {
    Q_OBJECT

  private slots:
    void a_channel_is_run_and_shown__part_of_TST_FLOW_130_and_TST_GUI_130() {
        const tests::ConfigFolder config;
        const tests::EngineFolder engine;
        const QTemporaryDir folder;
        const auto project = folder.filePath("water.matrix").toStdString();
        set_theme(true, 1.0);
        add_all_commands();
        Session session("window");
        MainWindow window(session);
        window.resize(1600, 1000);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QVERIFY(session.execute({"NewProject", {{"path", project}}}).ok());
        window.link().run({"NewStudy", {{"name", "channel"}, {"kind", "channel"}}});
        QTRY_VERIFY(session.find("channel").ok());
        window.link().run({"RunStudy", {{"study", "channel"}}});
        QTRY_VERIFY_WITH_TIMEOUT(window.link().jobs().back()->state != Job::State::kRunning, 120'000);
        const auto& job = *window.link().jobs().back();
        QVERIFY2(job.state == Job::State::kFinished, job.problem.text.c_str());

        window.open_page("results");
        auto* results = window.results();
        QVERIFY(results);
        QTRY_VERIFY(results->file().endsWith("result.pvd"));
        const auto times = results->times();
        QCOMPARE(times.size(), 5);
        for (int n = 0; n < 5; ++n) QVERIFY(std::abs(times[n] - 0.2 * (n + 1)) < 1e-6);
        const auto& fields = results->fields();
        const auto speed = std::ranges::find(fields, "velocity (m/s)", &ResultField::array);
        QVERIFY(speed != fields.end());
        results->draw_field(static_cast<int>(speed - fields.begin()), 0);
        results->set_time(times.front());
        const auto first = results->range_text();
        results->set_time(times.back());
        results->draw_field(static_cast<int>(speed - fields.begin()), 0);
        QVERIFY2(results->range_text() != first, "The values do not change with the time");
        if (const auto pictures = qEnvironmentVariable("MATRIX_PICTURES"); !pictures.isEmpty()) {
            results->fit();
            QTest::qWait(500);
            QVERIFY(window.grab().save(pictures + "/channel-dark.png"));
            QVERIFY(results->save_picture(pictures + "/channel-view-dark.png", {1200, 700}));
        }
        QVERIFY(results->apply_filter("Cut"));
        QVERIFY(results->apply_filter("StreamTracer"));
    }
};

int main(int argc, char** argv) {
    QSurfaceFormat::setDefaultFormat(QVTKOpenGLNativeWidget::defaultFormat());
    QCoreApplication::setAttribute(Qt::AA_ShareOpenGLContexts);
    QApplication program(argc, argv);
    QApplication::setStyle("Fusion");
    FlowTest tests;
    const int answer = QTest::qExec(&tests, argc, argv);
    paraview_core::stop();
    return answer;
}

#include "test_flow.moc"
