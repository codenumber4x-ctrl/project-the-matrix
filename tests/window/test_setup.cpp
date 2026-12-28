// TST-CORE-130 with clicks, and part of TST-GEO-130 and TST-RUN-133: a study with a picked face, conditions,
// and saved moments is built in the window, run, played, undone, saved, and opened again.
#include <QVTKOpenGLNativeWidget.h>

#include <QApplication>
#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QSlider>
#include <QSurfaceFormat>
#include <QTemporaryDir>
#include <QToolButton>

#include "adapters/commands/all_commands.hpp"
#include "apps/desktop/layout.hpp"
#include "apps/desktop/panels/timeline.hpp"
#include "apps/desktop/view/paraview_core.hpp"
#include "apps/desktop/view/results_view.hpp"
#include "apps/desktop/view/scene_view.hpp"
#include "apps/desktop/window.hpp"
#include "apps/desktop/windows/command_window.hpp"
#include "tests/config_folder.hpp"
#include "tests/engine_folder.hpp"
#include "tests/window/helpers.hpp"

using namespace matrix;
using namespace matrix::desktop;

namespace {

constexpr int kLong = 120'000;  // ms

/// Clicks the button with this text on the page that is open.
void press(MainWindow& window, const QString& text) {
    for (auto* button : window.findChildren<QAbstractButton*>()) {
        if (button->text() == text && button->isVisible() && button->isEnabled()) {
            QTest::mouseClick(button, Qt::LeftButton);
            return;
        }
    }
    QFAIL(qPrintable("There is no button " + text));
}

/// Fills the form that is open as a person would, and starts it.
void fill(MainWindow& window, const QList<std::pair<QString, QString>>& values) {
    CommandWindow* form = nullptr;
    QTRY_VERIFY((form = window.findChild<CommandWindow*>()) != nullptr);
    for (const auto& [name, value] : values) {
        auto* field = form->findChild<QWidget*>(name);
        QVERIFY2(field != nullptr, qPrintable(name));
        if (auto* choice = qobject_cast<QComboBox*>(field)) {
            const int row = choice->findText(value);
            QVERIFY2(row >= 0, qPrintable(name + " has no " + value));
            choice->setCurrentIndex(row);
            continue;
        }
        auto* line = qobject_cast<QLineEdit*>(field);
        if (line == nullptr) line = field->findChild<QLineEdit*>();
        QVERIFY2(line != nullptr, qPrintable(name));
        line->clear();
        QTest::keyClicks(line, value);
    }
    const QPointer<CommandWindow> open = form;
    QTest::mouseClick(form->findChild<QPushButton*>("start"), Qt::LeftButton);
    QTRY_VERIFY2(open.isNull() || !open->isVisible(),
                 qPrintable(open ? open->findChild<QLabel*>("mistake")->text() : QString()));
    QTRY_VERIFY(open.isNull());
}

void choose(MainWindow& window, const QString& list, const QString& entry) {
    for (auto* box : window.findChildren<QComboBox*>()) {
        if (box->accessibleName() != list) continue;
        const int row = box->findText(entry);
        QVERIFY2(row >= 0, qPrintable(entry));
        box->setCurrentIndex(row);
        emit box->activated(row);
        return;
    }
    QFAIL(qPrintable("There is no list " + list));
}

void save_picture(MainWindow& window, const char* name) {
    if (const auto folder = qEnvironmentVariable("MATRIX_PICTURES"); !folder.isEmpty()) {
        window.save_window_picture(folder + "/" + name + ".png");
    }
}

}  // namespace

class SetupTest : public QObject {
    Q_OBJECT
  private slots:
    void a_picked_face_becomes_a_result_that_can_be_played() {
        const tests::ConfigFolder config;
        const tests::EngineFolder engine;
        const QTemporaryDir folder;
        const auto project = folder.filePath("leg.matrix");
        set_theme(false, 1.0);
        add_all_commands();
        Session session("window");
        MainWindow window(session);
        window.resize(1600, 1000);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        const auto run = [&](const char* name, const Json& inputs) {
            const auto done = session.execute({name, inputs});
            QVERIFY2(done.ok(), done.ok() ? "" : done.problem().text.c_str());
        };
        run("NewProject", {{"path", project.toStdString()}});
        run("ImportFile", {{"path", tests::body_part_file("FJ3365").string()},
                           {"units", "mm"},
                           {"kind", "bone"},
                           {"name", "femur"}});
        run("GenerateMesh", {{"parts", {"femur"}}, {"size", "20 mm"}, {"max_change", "2 mm"}});
        run("SetMaterial", {{"region", "femur"}, {"material", "compact bone"}});
        run("NewStudy", {{"name", "press"}, {"part", "femur"}, {"kind", "parts"}});
        run("NameRegion",
            {{"part", "femur"}, {"name", "knee"}, {"faces", {{"by", "along"}, {"share", {0, 0.1}}}}});

        // The upper end is picked with a click in the 3D view.
        window.open_page("physics");
        QTRY_VERIFY_WITH_TIMEOUT(window.settled() && window.scene()->drawn() == 1, kLong);
        window.scene()->look_from(Direction::kTop);
        window.scene()->fit();
        choose(window, "What a click selects", "Pick: faces up to an edge");
        auto* view = window.scene()->findChild<QVTKOpenGLNativeWidget*>();
        QTRY_VERIFY(!window.scene()->pick(view->rect().center()).isEmpty());
        QTest::mouseClick(view, Qt::LeftButton, {}, view->rect().center());
        QTRY_VERIFY(window.scene()->faces_shown() > 0);
        const auto shown = window.scene()->faces_shown();
        save_picture(window, "picked-faces");
        press(window, "Name region");
        fill(window, {{"name", "hip"}});
        QVERIFY(session.find("hip").ok());
        QCOMPARE(session.find("hip").value().settings["count"].get<long long>(), shown);

        press(window, "Hold");
        fill(window, {{"study", "press"}, {"region", "knee"}});
        press(window, "Load");
        fill(window, {{"study", "press"}, {"region", "hip"}, {"value", "[0 N, 0 N, -100 N]"}});
        const auto study = session.text("studies/press.yaml").value();
        QVERIFY(study.find("where: hip") != std::string::npos);
        window.link().undo();
        QVERIFY(session.text("studies/press.yaml").value() != study);
        window.link().redo();
        QCOMPARE(session.text("studies/press.yaml").value(), study);

        window.open_page("study");
        press(window, "Outputs");
        fill(window, {{"study", "press"}, {"every", "0.25 s"}});
        window.link().run({"RunStudy", {{"study", "press"}}});
        QTRY_VERIFY_WITH_TIMEOUT(window.link().jobs().back()->state != Job::State::kRunning, kLong);
        QVERIFY2(window.link().jobs().back()->state == Job::State::kFinished,
                 window.link().jobs().back()->problem.text.c_str());

        // Each saved moment can be reached with the slider.
        const auto look = [&](MainWindow& at) {
            at.open_page("results");
            at.selection().set({"run-1"});
            auto* slider = at.findChild<Timeline*>()->slider();
            QTRY_COMPARE_WITH_TIMEOUT(slider->maximum(), 3, kLong);
            QCOMPARE(at.results()->times(), QList<double>({0.25, 0.5, 0.75, 1.0}));
            QSet<QString> ranges;  // the load grows, so each moment has other values
            for (int moment = 0; moment < 4; ++moment) {
                slider->setValue(moment);
                QTest::qWait(300);
                ranges << at.results()->range_text();
            }
            QCOMPARE(ranges.size(), 4);
        };
        look(window);
        save_picture(window, "result-over-time");
        run("SaveProject", Json::object());
        window.link().close();
        window.link().open(project);
        QTRY_VERIFY(session.is_open());
        QCOMPARE(session.text("studies/press.yaml").value().find("every: 0.25 s") != std::string::npos, true);
        look(window);
    }
};

int main(int argc, char** argv) {
    QSurfaceFormat::setDefaultFormat(QVTKOpenGLNativeWidget::defaultFormat());
    QCoreApplication::setAttribute(Qt::AA_ShareOpenGLContexts);
    QApplication program(argc, argv);
    QApplication::setStyle("Fusion");
    SetupTest tests;
    const int answer = QTest::qExec(&tests, argc, argv);
    paraview_core::stop();
    return answer;
}

#include "test_setup.moc"
