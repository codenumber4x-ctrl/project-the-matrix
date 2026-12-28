// TST-TOOL-131 in the window: a solver and a mesher that only the tests know are chosen, run, and watched.
#include <QApplication>
#include <QTemporaryDir>

#include "adapters/commands/all_commands.hpp"
#include "apps/desktop/window.hpp"
#include "tests/config_folder.hpp"
#include "tests/engine_folder.hpp"
#include "tests/window/helpers.hpp"

using namespace matrix;
using namespace matrix::desktop;

class SwapTest : public QObject {
    Q_OBJECT

    /// Does a command as a button does, and gives the job when it is over.
    static const Job& done(MainWindow& window, const std::string& command, const Json& inputs) {
        const auto before = window.link().jobs().size();
        window.link().run({command, inputs});
        const auto over = [&] {
            const auto& jobs = window.link().jobs();
            return jobs.size() > before && jobs.back()->state != Job::State::kRunning;
        };
        static_cast<void>(QTest::qWaitFor(over, 120'000));
        return *window.link().jobs().back();
    }

  private slots:
    void another_solver_and_mesher_work_in_the_window() {
        const tests::ConfigFolder config;
        const tests::EngineFolder engine;
        ::setenv("LD_PRELOAD", MATRIX_STAND_IN, 1);  // for the engine, which this window starts
        const QTemporaryDir folder;
        const auto project = folder.filePath("leg.matrix").toStdString();
        add_all_commands();
        Session session("window");
        MainWindow window(session);
        window.show();
        QVERIFY(session.execute({"NewProject", {{"path", project}}}).ok());
        const Json bone = {{"path", tests::body_part_file("FJ3365").string()},
                           {"units", "mm"},
                           {"kind", "bone"},
                           {"name", "femur"}};
        QVERIFY(session.execute({"ImportFile", bone}).ok());
        QVERIFY(session.execute({"NewStudy", {{"name", "moved"}, {"part", "femur"}}}).ok());
        const std::pair<const char*, Json> values[] = {{"mesh.mesher", "stand-in-mesher"},
                                                       {"mesh.size", "6 mm"},
                                                       {"steps[0].solver", "stand-in-solver"},
                                                       {"steps[0].conditions[1].kind", "move"},
                                                       {"steps[0].conditions[1].value", "0 mm, 0 mm, -1 mm"}};
        for (const auto& [name, value] : values) {
            const auto set =
                session.execute({"SetValue", {{"item", "moved"}, {"name", name}, {"value", value}}});
            QVERIFY2(set.ok(), set.ok() ? "" : (std::string(name) + ": " + set.problem().text).c_str());
        }
        const auto* run = &done(window, "RunStudy", {{"study", "moved"}});
        QVERIFY2(run->state == Job::State::kFinished, run->problem.text.c_str());
        const auto summary = files::read_all(std::filesystem::path(project) / "runs/run-1/summary.json");
        QVERIFY(summary.ok());
        QVERIFY(Json::parse(summary.value())["versions"].contains("stand-in-solver"));
        ::unsetenv("LD_PRELOAD");
    }
};

QTEST_MAIN(SwapTest)
#include "test_swap.moc"
