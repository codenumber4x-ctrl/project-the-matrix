// The Render page: a bone, a camera, and its picture, made with Mitsuba and found again after opening.
// Run with MATRIX_PICTURES=FOLDER to keep a picture of the page.
#include <QVTKOpenGLNativeWidget.h>

#include <QApplication>
#include <QSurfaceFormat>
#include <QTemporaryDir>

#include "adapters/commands/all_commands.hpp"
#include "apps/desktop/layout.hpp"
#include "apps/desktop/view/paraview_core.hpp"
#include "apps/desktop/view/picture_view.hpp"
#include "apps/desktop/window.hpp"
#include "tests/config_folder.hpp"
#include "tests/window/helpers.hpp"

using namespace matrix;
using namespace matrix::desktop;

class RenderTest : public QObject {
    Q_OBJECT

  private slots:
    void a_bone_is_rendered_shown_and_found_again() {
        const tests::ConfigFolder config;
        const QTemporaryDir folder;
        const auto project = folder.filePath("leg.matrix").toStdString();
        set_theme(false, 1.0);
        add_all_commands();
        Session session("window");
        MainWindow window(session);
        window.resize(1600, 1000);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        const auto run = [&](const std::string& name, const Json& inputs) {
            const auto done = session.execute({name, inputs});
            if (!done) qWarning("%s", done.problem().text.c_str());
            return done.ok();
        };
        QVERIFY(run("NewProject", {{"path", project}}));
        QVERIFY(run("ImportFile", {{"path", tests::body_part_file("FJ3365").string()},
                                   {"units", "mm"},
                                   {"kind", "bone"},
                                   {"name", "femur"}}));
        // Opening a project leads to its first page, a little later.
        QTRY_VERIFY(window.windowTitle().startsWith("leg"));
        window.open_page("render");
        QVERIFY(!window.pictures()->isVisible());
        QVERIFY(run("NewCamera", {{"name", "front"}, {"view", "corner"}}));
        QVERIFY(run("SetValue", {{"item", "front"}, {"name", "quality.rays"}, {"value", 32}}));
        window.link().run({"RenderImage", {{"camera", "front"}}});
        QTRY_VERIFY(!window.link().jobs().empty());
        const auto& job = *window.link().jobs().back();
        QTRY_VERIFY_WITH_TIMEOUT(job.state != Job::State::kRunning, 300'000);
        QVERIFY2(job.state == Job::State::kFinished, job.problem.text.c_str());
        const auto shown = [&] { return window.pictures()->file().endsWith("runs/picture-1/picture.png"); };
        QTRY_VERIFY2(shown(), qPrintable("Shown: " + window.pictures()->file() + ", item " +
                                         window.pictures()->item()));
        QTRY_VERIFY(window.pictures()->isVisible());
        QCOMPARE(QPixmap(window.pictures()->file()).size(), QSize(1280, 720));
        if (const auto pictures = qEnvironmentVariable("MATRIX_PICTURES"); !pictures.isEmpty()) {
            QTest::qWait(500);
            QVERIFY(window.grab().save(pictures + "/render-page.png"));
            QVERIFY(QFile::copy(window.pictures()->file(), pictures + "/render-page-picture.png"));
        }
        session.close();
        QTRY_VERIFY(!window.windowTitle().startsWith("leg"));
        QVERIFY(run("OpenProject", {{"path", project}}));
        QTRY_VERIFY(window.windowTitle().startsWith("leg"));
        window.open_page("render");
        QTRY_VERIFY(window.pictures()->isVisible());
        QTRY_VERIFY(window.pictures()->file().endsWith("runs/picture-1/picture.png"));
    }
};

int main(int argc, char** argv) {
    QSurfaceFormat::setDefaultFormat(QVTKOpenGLNativeWidget::defaultFormat());
    QCoreApplication::setAttribute(Qt::AA_ShareOpenGLContexts);
    QApplication program(argc, argv);
    QApplication::setStyle("Fusion");
    RenderTest tests;
    const int answer = QTest::qExec(&tests, argc, argv);
    paraview_core::stop();
    return answer;
}

#include "test_render.moc"
