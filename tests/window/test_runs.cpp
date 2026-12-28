// A study started from the window runs in the engine, and the window only watches it.
#include <QVTKOpenGLNativeWidget.h>

#include <QApplication>
#include <QSignalSpy>
#include <QSurfaceFormat>
#include <QTemporaryDir>

#include "adapters/commands/all_commands.hpp"
#include "apps/desktop/layout.hpp"
#include "apps/desktop/view/paraview_core.hpp"
#include "apps/desktop/window.hpp"
#include "tests/config_folder.hpp"
#include "tests/engine_folder.hpp"
#include "tests/window/helpers.hpp"

using namespace matrix;
using namespace matrix::desktop;

namespace {

constexpr int kLong = 120'000;  // ms

const Job& newest(const MainWindow& window) { return *window.link().jobs().back(); }

}  // namespace

class RunsTest : public QObject {
    Q_OBJECT

    /// A new study of the thigh bone with elements of this size.
    static void add_study(Session& session, const std::string& name, const std::string& size) {
        const Json inputs = {{"name", name}, {"part", "femur"}};
        QVERIFY(session.execute({"NewStudy", inputs}).ok());
        const auto set =
            session.execute({"SetValue", {{"item", name}, {"name", "mesh.size"}, {"value", size}}});
        QVERIFY2(set.ok(), set.ok() ? "" : set.problem().text.c_str());
    }
    static std::string state_of(const Session& session, const std::string& run) {
        const auto item = session.find(run);
        return item ? item.value().state : "gone";
    }

  private slots:
    void a_run_is_watched_left_found_again_and_cancelled() {
        const tests::ConfigFolder config;
        const tests::EngineFolder engine;
        const QTemporaryDir folder;
        const auto project = folder.filePath("leg.matrix").toStdString();
        set_theme(false, 1.0);
        add_all_commands();
        {
            Session session("window");
            MainWindow window(session);
            window.show();
            QVERIFY(QTest::qWaitForWindowExposed(&window));
            QVERIFY(session.execute({"NewProject", {{"path", project}}}).ok());
            const Json bone = {{"path", tests::body_part_file("FJ3365").string()},
                               {"units", "mm"},
                               {"kind", "bone"},
                               {"name", "femur"}};
            QVERIFY(session.execute({"ImportFile", bone}).ok());
            add_study(session, "quick", "20 mm");
            add_study(session, "long", "3 mm");

            window.link().run({"RunStudy", {{"study", "quick"}}});
            QTRY_VERIFY_WITH_TIMEOUT(newest(window).state == Job::State::kFinished, kLong);
            QCOMPARE(newest(window).share, 1.0);
            QCOMPARE(state_of(session, "run-1"), std::string("ok"));

            // A run that fails is a failed job with its reason.
            window.link().run({"RunStudy", {{"study", "nothing"}}});
            QTRY_VERIFY(newest(window).state == Job::State::kFailed);
            QCOMPARE(newest(window).problem.code, std::string("E-NOTFOUND"));

            window.link().run({"RunStudy", {{"study", "long"}}});
            QTRY_COMPARE_WITH_TIMEOUT(state_of(session, "run-2"), std::string("running"), kLong);
        }  // the window closes, and the run goes on
        QVERIFY(engine.process_of_engine() > 0);
        QVERIFY(!links::read_run(std::filesystem::path(project) / "runs/run-2").value().is_over());

        Session session("window");
        MainWindow window(session);
        window.show();
        window.link().open(QString::fromStdString(project));
        QTRY_VERIFY(window.link().jobs().size() == 1);
        QVERIFY(newest(window).state == Job::State::kRunning);
        QTRY_VERIFY(!newest(window).text.isEmpty());
        window.link().stop(newest(window).number);
        QTRY_VERIFY_WITH_TIMEOUT(newest(window).state == Job::State::kStopped, kLong);
        QCOMPARE(state_of(session, "run-2"), std::string("failed"));

        // One step back takes the whole run out, and one forward brings it again with its end.
        window.link().undo();
        QCOMPARE(state_of(session, "run-2"), std::string("gone"));
        window.link().redo();
        QCOMPARE(state_of(session, "run-2"), std::string("failed"));
    }
};

int main(int argc, char** argv) {
    QSurfaceFormat::setDefaultFormat(QVTKOpenGLNativeWidget::defaultFormat());
    QCoreApplication::setAttribute(Qt::AA_ShareOpenGLContexts);
    QApplication program(argc, argv);
    QApplication::setStyle("Fusion");
    RunsTest tests;
    const int answer = QTest::qExec(&tests, argc, argv);
    paraview_core::stop();
    return answer;
}

#include "test_runs.moc"
