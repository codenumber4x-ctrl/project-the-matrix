// The whole window, used as a person does: with the mouse and with keys.
#include <QVTKOpenGLNativeWidget.h>
#include <pqPythonShell.h>

#include <QAbstractButton>
#include <QApplication>
#include <QComboBox>
#include <QDialog>
#include <QElapsedTimer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMenuBar>
#include <QProcess>
#include <QSignalSpy>
#include <QSurfaceFormat>
#include <QTabWidget>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTest>
#include <algorithm>

#include "adapters/commands/all_commands.hpp"
#include "apps/desktop/forms/form_builder.hpp"
#include "apps/desktop/layout.hpp"
#include "apps/desktop/menus.hpp"
#include "apps/desktop/pages/details.hpp"
#include "apps/desktop/pages/outline.hpp"
#include "apps/desktop/panels/console.hpp"
#include "apps/desktop/panels/plot.hpp"
#include "apps/desktop/view/paraview_core.hpp"
#include "apps/desktop/view/results_view.hpp"
#include "apps/desktop/view/scene_view.hpp"
#include "apps/desktop/window.hpp"
#include "apps/desktop/windows/command_window.hpp"
#include "apps/desktop/windows/search.hpp"
#include "core/settings/settings.hpp"
#include "tests/config_folder.hpp"
#include "tests/window/helpers.hpp"

using namespace matrix;
using namespace matrix::desktop;

namespace {

template <class T>
T* top_window() {
    for (auto* widget : QApplication::topLevelWidgets()) {
        if (auto* found = qobject_cast<T*>(widget); found && found->isVisible()) return found;
    }
    return nullptr;
}

/// Counts colours, so that a picture that is empty or of one colour is noticed.
int colours_in(const QImage& picture) {
    QSet<QRgb> found;
    for (int y = 0; y < picture.height(); y += 3) {
        for (int x = 0; x < picture.width(); x += 3) found.insert(picture.pixel(x, y));
    }
    return static_cast<int>(found.size());
}

}  // namespace

class WindowTest : public QObject {
    Q_OBJECT

    std::unique_ptr<tests::ConfigFolder> config_;
    std::unique_ptr<QTemporaryDir> folder_;
    std::unique_ptr<Session> session_;
    std::unique_ptr<MainWindow> window_;

    void add(const Json& inputs) {
        const auto outcome = session_->execute({"TestAddItem", inputs});
        QVERIFY2(outcome.ok(), outcome.ok() ? "" : outcome.problem().text.c_str());
    }

    /// A project with an arm bone, a muscle, a study, and a run with known values.
    void fill() {
        std::filesystem::create_directories(session_->folder() / "runs" / "run-1");
        std::filesystem::create_directories(session_->folder() / "geometry");
        for (const std::string shape : {"FJ3368", "FJ1478"}) {
            std::filesystem::copy_file(tests::body_part_file(shape),
                                       session_->folder() / "geometry" / (shape + ".obj"));
        }
        tests::write_result(session_->folder() / "runs" / "run-1" / "result.vtu");
        add({{"kind", "part"},
             {"name", "Humerus"},
             {"file", "geometry/FJ3368.obj"},
             {"tags", {"bone"}},
             {"settings", {{"units", "mm"}}}});
        add({{"kind", "part"},
             {"name", "Biceps"},
             {"file", "geometry/FJ1478.obj"},
             {"tags", {"muscle"}},
             {"settings", {{"units", "mm"}}},
             {"state", "warning"},
             {"note", "Two edges are open"}});
        add({{"kind", "study"}, {"name", "Lift"}});
        add({{"kind", "run"}, {"name", "Lift, run 1"}, {"file", "runs/run-1"}});
        QTRY_VERIFY(window_->scene()->drawn() == 2 && !window_->scene()->loading());
    }

    QString id_of(const std::string& name) {
        const auto item = session_->find(name);
        return item ? QString::fromStdString(item.value().id) : QString();
    }

    void nothing_blocks() {
        QVERIFY(!QApplication::activeModalWidget());
        bool turned = false;
        QTimer::singleShot(0, this, [&] { turned = true; });
        QTRY_VERIFY_WITH_TIMEOUT(turned, 1000);
    }

  private slots:
    void initTestCase() {
        config_ = std::make_unique<tests::ConfigFolder>();
        add_all_commands();
        tests::add_test_commands();
        set_theme(false, 1.0);
    }

    void init() {
        folder_ = std::make_unique<QTemporaryDir>();
        session_ = std::make_unique<Session>("window");
        window_ = std::make_unique<MainWindow>(*session_);
        connect(&window_->link(), &SessionLink::failed, this,
                [](const QString& label, const Problem& problem) {
                    qInfo("%s: %s", qPrintable(label), problem.text.c_str());
                });
        window_->resize(1440, 900);
        window_->show();
        QVERIFY(QTest::qWaitForWindowExposed(window_.get()));
    }

    void cleanup() {
        window_.reset();
        session_.reset();
    }

    void new_project() {
        const auto made = session_->execute(
            {"NewProject", {{"path", folder_->filePath("arm.matrix").toStdString()}, {"name", "Arm"}}});
        QVERIFY2(made.ok(), made.ok() ? "" : made.problem().text.c_str());
        QTRY_VERIFY(window_->outline()->isVisible());
    }

    void starts_with_the_start_screen() {
        QVERIFY(window_->findChild<QWidget*>("start_screen")->isVisible());
        QVERIFY(!window_->outline()->isVisible());
        new_project();
        QVERIFY(!window_->findChild<QWidget*>("start_screen")->isVisible());
        window_->link().close();
        QTRY_VERIFY(window_->findChild<QWidget*>("start_screen")->isVisible());
        // It is in the list now, and one key opens it.
        auto* recent = window_->findChild<QTableWidget*>("recent");
        QVERIFY(recent->rowCount() >= 1);
    }

    /// TST-GUI-101. The names come from the mockup.
    void every_page_and_window_opens() {
        new_project();
        fill();
        QFile file(QString(MATRIX_SOURCE_FOLDER) + "/design/gui/mockup.json");
        QVERIFY(file.open(QIODevice::ReadOnly));
        const auto planned = QJsonDocument::fromJson(file.readAll())["pages"].toArray();
        QCOMPARE(planned.size(), static_cast<int>(all_pages().size()));
        for (int i = 0; i < planned.size(); ++i) {
            const auto& page = all_pages()[static_cast<std::size_t>(i)];
            QCOMPARE(page.name, planned[i]["name"].toString());
            window_->open_page(page.key);
            QCOMPARE(window_->page(), page.key);
            nothing_blocks();
        }
        // Each command has a form, and each form has one field for each input.
        int forms = 0;
        for (const auto& info : list_commands()) {
            if (info.inputs.empty()) continue;
            window_->run_action({{}, QString::fromStdString(info.name)});
            auto* form = top_window<CommandWindow>();
            QVERIFY2(form, info.name.c_str());
            for (const auto& input : info.inputs) {
                QVERIFY2(form->findChild<QWidget*>(QString::fromStdString(input.name)), input.name.c_str());
            }
            delete form;
            ++forms;
        }
        QVERIFY(forms > 5);
        for (const char* own :
             {"@settings", "@reference", "@keys", "@guide", "@about", "@licences", "@search"}) {
            window_->run_action({{}, own});
            auto* dialog = top_window<QDialog>();
            QVERIFY2(dialog, own);
            nothing_blocks();
            delete dialog;
        }
    }

    /// Menus of docs/interfaces/gui.md. What does not work yet says so.
    void menus_show_everything() {
        new_project();
        const auto planned = all_menus();
        const auto shown = window_->menuBar()->actions();
        QCOMPARE(shown.size(), static_cast<qsizetype>(planned.size()));
        for (std::size_t m = 0; m < planned.size(); ++m) {
            const auto entries = shown[static_cast<qsizetype>(m)]->menu()->actions();
            QCOMPARE(entries.size(), static_cast<qsizetype>(planned[m].entries.size()));
            for (std::size_t i = 0; i < planned[m].entries.size(); ++i) {
                const auto& action = planned[m].entries[i].action;
                const auto* entry = entries[static_cast<qsizetype>(i)];
                if (action.label.isEmpty() || entry->menu()) continue;
                if (!can_run(action) || action.command == "@later") {
                    QVERIFY2(!entry->isEnabled() && entry->text().contains("later"),
                             qPrintable(action.label));
                }
            }
        }
    }

    /// TST-GUI-102
    void states_say_what_to_do() {
        new_project();
        for (const auto& page : all_pages()) {
            if (page.later) continue;
            window_->open_page(page.key);
            const auto texts = [&] {
                QStringList all;
                for (const auto* label : window_->details()->findChildren<QLabel*>()) all << label->text();
                for (const auto* button : window_->details()->findChildren<QAbstractButton*>())
                    all << button->text();
                return all.join('|');
            };
            const std::string key = page.key.toStdString();
            QCOMPARE(window_->details()->state(), PageState::kEmpty);
            QVERIFY(texts().contains(page.empty_text));
            QVERIFY(texts().contains(page.empty_actions.front().label));

            window_->link().run({"TestEnd-" + key, {{"answer", "wrong"}}});
            QTRY_COMPARE(window_->details()->state(), PageState::kError);
            QVERIFY(texts().contains("The value is wrong") && texts().contains("Give another value"));
            QCOMPARE(window_->lower()->currentIndex(), 0);

            window_->link().run({"TestEnd-" + key, {{"answer", "missing"}}});
            QTRY_COMPARE(window_->details()->state(), PageState::kMissingTool);
            QVERIFY(texts().contains("TestTool is not installed") && texts().contains("Install TestTool"));

            window_->link().run({"TestWait-" + key, Json::object()});
            QTRY_COMPARE(window_->details()->state(), PageState::kBusy);
            QVERIFY(texts().contains("Cancel"));
            nothing_blocks();
            window_->link().stop(window_->link().jobs().back()->number);
            QTRY_COMPARE(window_->link().running(), 0);
            QTRY_COMPARE(window_->details()->state(), PageState::kEmpty);
        }
    }

    /// TST-GUI-104, for the first steps of a study: each is done without a mouse, and with the same result.
    void keys_are_enough() {
        new_project();
        fill();
        const auto before = session_->items();
        window_->selection().set({id_of("Biceps")});
        window_->activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(window_.get()));
        QTest::keyClick(window_.get(), Qt::Key_K, Qt::ControlModifier);
        QTRY_VERIFY(top_window<SearchWindow>());
        auto* search = top_window<SearchWindow>();
        QTest::keyClicks(search->words(), "rename");
        QVERIFY(search->list()->currentItem()->text().startsWith("Rename"));
        QTest::keyClick(search->words(), Qt::Key_Return);
        QTRY_VERIFY(top_window<QDialog>());
        auto* field = top_window<QDialog>()->findChild<QLineEdit*>();
        field->selectAll();
        QTest::keyClicks(field, "Upper arm muscle");
        QTest::keyClick(field, Qt::Key_Return);
        QTRY_VERIFY(session_->find("Upper arm muscle").ok());

        // The same by command, then compared.
        QTest::keyClick(window_.get(), Qt::Key_Z, Qt::ControlModifier);
        QTRY_VERIFY(session_->find("Biceps").ok());
        QCOMPARE(session_->items().size(), before.size());
        QVERIFY(session_->can_redo());
        QTest::keyClick(window_.get(), Qt::Key_Y, Qt::ControlModifier);
        QTRY_VERIFY(session_->find("Upper arm muscle").ok());

        QTest::keyClick(window_.get(), Qt::Key_2, Qt::ControlModifier);
        QCOMPARE(window_->page(), "mesh");
        QTest::keyClick(window_.get(), Qt::Key_F, Qt::ControlModifier);
        QTRY_VERIFY(window_->outline()->search()->hasFocus());
        QTest::keyClicks(window_->outline()->search(), "kind:bone");
        QTest::keyClick(window_->outline()->search(), Qt::Key_Return);
        QCOMPARE(window_->selection().ids(), QStringList{id_of("Humerus")});
        // Everything that can be used can be reached with Tab.
        for (const auto* button : window_->findChildren<QAbstractButton*>()) {
            if (!button->isVisible() || !button->isEnabled() || button->text().isEmpty()) continue;
            QVERIFY2(button->focusPolicy() & Qt::TabFocus, qPrintable(button->text()));
        }
    }

    void controls_have_names() {
        new_project();
        fill();
        window_->selection().set({id_of("Biceps")});
        for (const auto* box : window_->findChildren<QComboBox*>()) {
            if (box->isVisible()) QVERIFY2(!box->accessibleName().isEmpty(), qPrintable(box->currentText()));
        }
        for (const auto* view : window_->findChildren<QAbstractItemView*>()) {
            if (view->isVisible())
                QVERIFY2(!view->accessibleName().isEmpty(), view->metaObject()->className());
        }
    }

    void sizes_data() {
        QTest::addColumn<QSize>("size");
        QTest::addColumn<double>("text");
        QTest::newRow("laptop") << QSize(1280, 720) << 1.0;
        QTest::newRow("large screen") << QSize(2560, 1440) << 1.0;
        QTest::newRow("large text") << QSize(2560, 1440) << 2.0;
    }

    /// TST-GUI-106, and the first half of TST-GUI-105.
    void sizes() {
        QFETCH(QSize, size);
        QFETCH(double, text);
        new_project();
        fill();
        window_->apply_theme(false, text);
        window_->resize(size);
        QTRY_COMPARE(window_->size(), size);
        for (const auto& page : all_pages()) {
            window_->open_page(page.key);
            QTest::qWait(50);
            const QRect whole(QPoint(0, 0), window_->size());
            QList<const QAbstractButton*> buttons;
            for (const auto* button : window_->findChildren<QAbstractButton*>()) {
                if (!button->isVisible() || button->text().isEmpty() || button->objectName() == "search")
                    continue;
                if (button->parentWidget()->inherits("QTableWidget")) continue;
                // Parts that scroll may lie outside until they are scrolled to.
                bool scrolls = false;
                for (auto* up = button->parentWidget(); up; up = up->parentWidget()) {
                    scrolls = scrolls || up->inherits("QScrollArea") || up->inherits("QTabBar");
                }
                if (scrolls) continue;
                const QRect place(button->mapTo(window_.get(), QPoint(0, 0)), button->size());
                QVERIFY2(whole.contains(place),
                         qPrintable(page.key + ": " + button->text() + " is out of reach"));
                const int wanted =
                    button->fontMetrics().horizontalAdvance(QString(button->text()).remove('&'));
                QVERIFY2(button->width() >= wanted,
                         qPrintable(page.key + ": " + button->text() + " is cut off"));
                for (const auto* other : buttons) {
                    const QRect there(other->mapTo(window_.get(), QPoint(0, 0)), other->size());
                    QVERIFY2(!there.intersects(place),
                             qPrintable(button->text() + " covers " + other->text()));
                }
                buttons << button;
            }
            QVERIFY(window_->scene()->isHidden() || window_->scene()->height() >= 120);
        }
        window_->apply_theme(false, 1.0);
    }

    void selection_is_shared() {
        new_project();
        fill();
        auto* scene = window_->scene();
        scene->look_from(Direction::kFront);
        // Looks for a place where each part is on top, then clicks there.
        for (const char* name : {"Humerus", "Biceps"}) {
            const QString id = id_of(name);
            QPoint place(-1, -1);
            for (int y = 10; y < scene->height() - 10 && place.x() < 0; y += 9) {
                for (int x = 10; x < scene->width() - 110 && place.x() < 0; x += 9) {
                    if (scene->pick({x, y}) == id) place = {x, y};
                }
            }
            QVERIFY2(place.x() >= 0, name);
            QTest::mouseClick(scene->findChild<QWidget*>("view3d"), Qt::LeftButton, {}, place);
            QTRY_COMPARE(window_->selection().ids(), QStringList{id});
            QCOMPARE(window_->outline()->tree()->selectedItems().size(), 1);
            QCOMPARE(window_->outline()->tree()->selectedItems().front()->text(0), QString(name));
            QCOMPARE(window_->details()->findChild<QLabel*>("details_name")->text(), QString(name));
        }
        // Both at once, with a box around everything.
        const auto all = scene->pick_in(QRect(0, 0, scene->width(), scene->height()));
        QCOMPARE(all.size(), 2);
        // A hidden part cannot be picked, but it stays in the project.
        scene->hide_others({id_of("Humerus")});
        QCOMPARE(scene->pick_in(QRect(0, 0, scene->width(), scene->height())), QStringList{id_of("Humerus")});
        QCOMPARE(session_->items().size(), 4U);
        QVERIFY(!session_->find("Biceps").value().suppressed);
        scene->show_all();
        QCOMPARE(scene->pick_in(QRect(0, 0, scene->width(), scene->height())).size(), 2);
    }

    void problems_select_their_item() {
        new_project();
        fill();
        auto* table = window_->findChild<QTableWidget*>("problems");
        int row = -1;
        for (int i = 0; i < table->rowCount(); ++i) {
            if (table->item(i, 2)->text() == "Biceps") row = i;
        }
        QVERIFY(row >= 0);
        QVERIFY(table->item(row, 1)->text().contains("Two edges are open"));
        emit table->cellClicked(row, 1);
        QCOMPARE(window_->selection().ids(), QStringList{id_of("Biceps")});
    }

    void details_change_the_project() {
        new_project();
        fill();
        window_->selection().set({id_of("Humerus")});
        auto* name = window_->details()->findChild<QLineEdit*>("item_name");
        QVERIFY(name);
        name->selectAll();
        QTest::keyClicks(name, "Upper arm");
        QTest::keyClick(name, Qt::Key_Return);
        QTRY_VERIFY(session_->find("Upper arm").ok());
        auto* box = window_->details()->findChild<QAbstractButton*>("suppressed");
        QTRY_VERIFY(window_->details()->findChild<QAbstractButton*>("suppressed"));
        box = window_->details()->findChild<QAbstractButton*>("suppressed");
        box->click();
        QTRY_VERIFY(session_->find("Upper arm").value().suppressed);
        QTRY_COMPARE(window_->scene()->drawn(), 1);
    }

    /// A study is a text file. One value changes there, and the comment beside it stays.
    void details_change_a_study() {
        new_project();
        const std::string text =
            "format: 1\nstudy: lift\nsteps:\n  - id: press\n    conditions:\n"
            "      - {kind: load, where: hip, value: [0 N, 0 N, -684 N]}  # standing\n"
            "    settings: {steps: 5}\n";
        add({{"kind", "study"}, {"name", "Lift"}, {"file", "studies/lift.yaml"}, {"text", text}});
        window_->selection().set({id_of("Lift")});
        const auto change = [&](const QString& place, const QString& now) {
            QTRY_VERIFY(window_->details()->findChild<QLineEdit*>(place));
            auto* field = window_->details()->findChild<QLineEdit*>(place);
            field->setFocus();
            field->selectAll();
            QTest::keyClicks(field, now);
            QTest::keyClick(field, Qt::Key_Return);
        };
        QCOMPARE(window_->details()->findChild<QLineEdit*>("steps[0].conditions[0].value")->text(),
                 "0 N, 0 N, -684 N");
        change("steps[0].conditions[0].value", "0 N, 5 N, -700 N");
        const auto study = [&] {
            return QString::fromStdString(session_->text("studies/lift.yaml").value());
        };
        QTRY_VERIFY(study().contains("[0 N, 5 N, -700 N]}  # standing"));
        change("steps[0].settings.steps", "8");
        QTRY_VERIFY(study().contains("steps: 8"));
        window_->link().undo(2);
        QCOMPARE(study().toStdString(), text);
    }

    void history_goes_back_to_a_moment() {
        new_project();
        const auto lines = session_->history().size();
        for (const char* name : {"A", "B", "C"}) add({{"kind", "study"}, {"name", name}});
        QTRY_COMPARE(window_->findChild<QTableWidget*>("history")->rowCount(), static_cast<int>(lines) + 3);
        emit window_->findChild<QTableWidget*>("history")->cellActivated(2, 0);  // the newest is on top
        QTRY_VERIFY(!session_->find("B").ok());
        QVERIFY(session_->find("A").ok() && !session_->find("C").ok());
        QTRY_VERIFY(session_->can_redo());
        emit window_->findChild<QTableWidget*>("history")->cellActivated(0, 0);
        QTRY_VERIFY(session_->find("C").ok());
    }

    void results_are_shown() {
        new_project();
        fill();
        window_->open_page("results");
        nothing_blocks();
        auto* results = window_->results();
        QVERIFY(results);
        QVERIFY(results->file().endsWith("result.vtu"));
        QCOMPARE(results->fields().size(), 3U);
        QVERIFY(results->can_deform());
        // The sum of all directions comes first. 200,000 Pa is shown as 200 kPa.
        QCOMPARE(results->range_text(), "0 to 200 kPa");
        results->draw_field(0, 0);
        QCOMPARE(results->range_text(), "0 to 5 mm");
        results->draw_field(0, 1);
        QCOMPARE(results->range_text(), "0 to 3 mm");
        results->draw_field(1, 0);
        QCOMPARE(results->range_text(), "-250 to 0 kPa");
        results->set_deform(10);
        QVERIFY(results->apply_filter("DataSetSurfaceFilter"));
        QVERIFY(!results->apply_filter("NoSuchFilter"));
        QMenu filters;
        ResultsView::fill_filters(filters, window_.get());
        QSet<QString> named;
        const std::function<void(const QMenu*)> read = [&](const QMenu* menu) {
            for (const auto* entry : menu->actions()) {
                entry->menu() ? read(entry->menu())
                              : static_cast<void>(named << QString(entry->text()).remove('&'));
            }
        };
        read(&filters);
        QVERIFY2(named.size() > 100, qPrintable(QString::number(named.size())));
        for (const char* name : {"Clip", "Slice", "Contour", "Stream Tracer", "Plot Over Line"})
            QVERIFY2(named.contains(name), name);
        const QString picture = folder_->filePath("result.png");
        QVERIFY(results->save_picture(picture, {800, 600}));
        QCOMPARE(QImage(picture).size(), QSize(800, 600));
        QVERIFY(colours_in(QImage(picture)) > 200);
        const QString table = folder_->filePath("values.csv");
        QVERIFY(!results->export_table(table).has_value());
        QFile file(table);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QVERIFY(QString(file.readLine()).contains("(m"));
        nothing_blocks();
    }

    void a_damaged_result_is_a_problem() {
        new_project();
        fill();
        const auto place = session_->folder() / "runs" / "run-1" / "result.vtu";
        std::filesystem::resize_file(place, 300);
        window_->open_page("results");
        nothing_blocks();
        QVERIFY(window_->results()->file().isEmpty());
        QCOMPARE(window_->findChild<QTableWidget*>("problems")->item(0, 2)->text(), "Lift, run 1");
        const auto problem = window_->results()->open_file("/no/such/file.vtu", "X");
        QVERIFY(problem.has_value());
        QCOMPARE(problem->code, "E-NOTFOUND");
    }

    void python_runs_beside_the_work() {
        new_project();
        window_->run_action({{}, "@panel:python"});
        window_->console()->run("print(6 * 7)");
        QTRY_VERIFY(window_->console()->text().contains("42"));
        // `project` is the one in the window, and the line shown for an action does the same as the action.
        add({{"kind", "study"}, {"name", "Lift"}});
        const Command rename{"RenameItem", {{"item", id_of("Lift").toStdString()}, {"name", "Zoë's lift"}}};
        window_->console()->run(show_as_python(rename));
        QTRY_VERIFY(session_->find("Zoë's lift").ok());
        QTRY_VERIFY(!window_->outline()->tree()->findItems("Zoë's lift", Qt::MatchRecursive).isEmpty());
        nothing_blocks();
    }

    /// TST-GUI-133. The loop would never end by itself, and the clicks come from the window while it runs.
    void the_scripting_window_can_be_stopped() {
        new_project();
        window_->run_action({{}, "@panel:python"});
        auto* console = window_->console();
        console->run("nonsense +");
        QTRY_VERIFY(console->text().contains("SyntaxError"));
        auto* stop = console->findChild<QAbstractButton*>("stop_script");
        for (const char* lines :
             {"while True: pass", "project.execute('TestWait-study')", "for i in range(10**12): i"}) {
            bool usable = false;
            QTimer::singleShot(400, this, [&] {
                usable = console->is_busy() && stop->isEnabled();
                window_->open_page("mesh");
                usable = usable && window_->page() == "mesh";
                stop->click();
            });
            QElapsedTimer clock;
            clock.start();
            console->run(lines);
            QVERIFY2(usable, lines);
            QVERIFY(clock.elapsed() < 10'000);
            QVERIFY(!console->is_busy() && !stop->isEnabled());
            QVERIFY(console->text().contains("KeyboardInterrupt"));
            window_->open_page("build");
        }
        console->run("print(6 * 7)");
        QTRY_VERIFY(console->text().contains("42"));
        nothing_blocks();
    }

    /// Part of TST-SET-130: the window starts as the settings of the user say, and writes them there.
    void theme_and_text_size_are_settings_of_the_user() {
        QVERIFY(!light_wanted() && text_scale_wanted() == 1.0);
        window_->apply_theme(true, 1.5);
        QCOMPARE(settings::value_of("appearance.theme").get<std::string>(), std::string("light"));
        QCOMPARE(settings::value_of("appearance.text_size").get<double>(), 150.0);
        QVERIFY(light_wanted() && text_scale_wanted() == 1.5);
        QVERIFY(settings::reset_setting("appearance.theme") &&
                settings::reset_setting("appearance.text_size"));
        QVERIFY(!light_wanted() && text_scale_wanted() == 1.0);
        set_theme(false, 1.0);
    }

    void long_work_can_be_cancelled() {
        new_project();
        QSignalSpy failed(&window_->link(), &SessionLink::failed);
        window_->link().run({"TestWait-mesh", Json::object()});
        QCOMPARE(window_->link().running(), 1);
        QTRY_VERIFY(window_->link().jobs().back()->share > 0.2);
        nothing_blocks();
        auto* jobs = window_->findChild<QTableWidget*>("jobs");
        qobject_cast<QAbstractButton*>(jobs->cellWidget(0, 5))->click();
        QTRY_COMPARE(window_->link().running(), 0);
        QCOMPARE(window_->link().jobs().back()->state, Job::State::kStopped);
        // The user stopped it, so it is not a failure.
        QCOMPARE(failed.size(), 0);
    }

    void closing_does_not_ask() {
        new_project();
        window_->link().run({"TestWait-study", Json::object()});
        QElapsedTimer clock;
        clock.start();
        QVERIFY(window_->close());
        window_.reset();
        QVERIFY(clock.elapsed() < 3000);
        window_ = std::make_unique<MainWindow>(*session_);
    }

    void the_picture_is_not_empty() {
        new_project();
        fill();
        window_->selection().set({id_of("Biceps")});
        const QString file = folder_->filePath("window.png");
        QVERIFY(window_->save_window_picture(file));
        const QImage picture(file);
        QCOMPARE(picture.size(), window_->size());
        // The bone and the muscle must be in it, not only the frame around the view.
        auto* view = window_->scene();
        const QRect place(view->mapTo(window_.get(), QPoint(0, 0)), view->size());
        QVERIFY(colours_in(picture.copy(place)) > 300);
        window_->apply_theme(true, 1.0);
        QVERIFY(window_->save_window_picture(file));
        const QImage light(file);
        QVERIFY(qGray(light.pixel(600, 5)) > qGray(picture.pixel(600, 5)) + 100);
        window_->apply_theme(false, 1.0);
    }

    void plots_follow_an_answer() {
        new_project();
        emit window_->link().reported("Force", {{"time_s", {0, 1, 2}}, {"force_N", {0, 5, 9}}});
        QCOMPARE(window_->plot()->data().curves.size(), 1U);
        QVERIFY(window_->plot()->isVisible());
    }

    void without_a_screen_it_says_so() {
        QProcess program;
        auto environment = QProcessEnvironment::systemEnvironment();
        for (const char* name : {"DISPLAY", "WAYLAND_DISPLAY", "QT_QPA_PLATFORM"}) environment.remove(name);
        program.setProcessEnvironment(environment);
        program.start(MATRIX_WINDOW_PROGRAM, QStringList());
        QVERIFY(program.waitForFinished(20000));
        QCOMPARE(program.exitCode(), 2);
        QVERIFY(program.readAllStandardError().contains("There is no screen"));
    }

    void the_program_saves_a_picture() {
        QProcess program;
        const QString file = folder_->filePath("start.png");
        program.start(MATRIX_WINDOW_PROGRAM, {"--picture", file, "--size", "1200x760", "--theme", "light"});
        QVERIFY(program.waitForFinished(60000));
        QCOMPARE(program.exitCode(), 0);
        QCOMPARE(QImage(file).size(), QSize(1200, 760));
        QVERIFY(colours_in(QImage(file)) > 20);
        program.start(MATRIX_WINDOW_PROGRAM, {"--page", "nothing"});
        QVERIFY(program.waitForFinished(20000));
        QCOMPARE(program.exitCode(), 2);
    }
};

int main(int argc, char** argv) {
    QSurfaceFormat::setDefaultFormat(QVTKOpenGLNativeWidget::defaultFormat());
    QCoreApplication::setAttribute(Qt::AA_ShareOpenGLContexts);
    QApplication program(argc, argv);
    QCoreApplication::setApplicationName("matrix-window-tests");
    QCoreApplication::setOrganizationName("the-matrix-tests");
    QApplication::setStyle("Fusion");
    WindowTest tests;
    const int answer = QTest::qExec(&tests, argc, argv);
    paraview_core::stop();
    return answer;
}

#include "test_window.moc"
