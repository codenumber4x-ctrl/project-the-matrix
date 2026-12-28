// The commands of studies and runs, on a project with real bones and a real muscle.
#include <algorithm>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "adapters/commands/all_commands.hpp"
#include "core/commands/session.hpp"
#include "tests/anatomy.hpp"
#include "tests/engine_folder.hpp"

namespace fs = std::filesystem;
using namespace matrix;
using Catch::Matchers::ContainsSubstring;

namespace {

/// A project with one shape as its part, without the window and without an import.
struct Project {
    files::ScratchFolder place;
    Session session{"test"};
    std::string part;

    Project(const std::string& shape, const std::string& name, std::vector<std::string> tags = {}) {
        static const bool added = [] {
            add_all_commands();
            add_command({.name = "AddTestPart",
                         .group = "",
                         .label = "",
                         .help = "",
                         .inputs = {{"name", "text", "", true, nullptr, {}},
                                    {"file", "text", "", true, nullptr, {}},
                                    {"tags", "table", "", true, nullptr, {}}},
                         .changes_project = true,
                         .command_line = "",
                         .python = ""},
                        [](Session& session, const Json& inputs, Progress&) -> Outcome<Result> {
                            Item item;
                            item.id = session.new_id("part");
                            item.kind = "part";
                            item.name = inputs.at("name");
                            item.file = inputs.at("file");
                            item.state = "ok";
                            item.tags = inputs.at("tags").get<std::vector<std::string>>();
                            item.settings = {{"units", "mm"}, {"credit", "BodyParts3D"}};
                            if (const auto done = session.put(item); !done) return done;
                            return Result{{{"item", item.id}}, {}};
                        });
            return true;
        }();
        REQUIRE(added);
        ::setenv("XDG_CONFIG_HOME", (place.path() / "config").c_str(), 1);  // not those of the user
        ::setenv("XDG_STATE_HOME", (place.path() / "state").c_str(), 1);
        REQUIRE(session.execute({"NewProject", {{"path", folder().string()}, {"name", "test"}}}).ok());
        fs::create_directories(folder() / "geometry");
        fs::copy_file(tests::body_part_file(shape), folder() / "geometry/part.obj");
        part =
            run("AddTestPart", {{"name", name}, {"file", "geometry/part.obj"}, {"tags", tags}}).value["item"];
    }

    [[nodiscard]] fs::path folder() const { return place.path() / "body.matrix"; }

    Result run(const std::string& command, const Json& inputs, Progress* progress = nullptr) {
        auto result = session.execute({command, inputs}, progress);
        if (!result) FAIL(command << ": " << result.problem().text << ". " << result.problem().fix);
        return result.value();
    }

    /// The new study, but with wide elements, so that a run takes seconds.
    void make_quick(const std::string& study, const std::string& size) {
        run("SaveProject", Json::object());
        const auto path = folder() / "studies" / (study + ".yaml");
        auto text = files::read_all(path).value();
        const std::string old = "  # size: 5 mm";
        REQUIRE(text.find(old) != std::string::npos);
        text.replace(text.find(old), old.size(), "  size: " + size);
        REQUIRE(files::write_safely(path, text).ok());
    }
};

}  // namespace

TEST_CASE("a new study of a bone or a muscle can be run at once", "[engine][febio][ftetwild]") {
    const tests::EngineFolder engine;
    const bool muscle = GENERATE(false, true);
    Project project(muscle ? "FJ1478" : "FJ3365", muscle ? "biceps, long head" : "femur",
                    muscle ? std::vector<std::string>{"muscle"} : std::vector<std::string>{});
    const auto made = project.run("NewStudy", {{"name", "first"}, {"part", project.part}});
    CHECK(made.value["file"] == "studies/first.yaml");

    const auto checked = project.run("CheckStudy", {{"study", "first"}});
    CHECK(checked.value["ready"] == true);
    CHECK(checked.value["problems"].empty());

    project.make_quick("first", muscle ? "8 mm" : "20 mm");
    std::vector<double> shares;
    std::string told;
    Progress progress;
    progress.tell = [&](double share, const std::string& text) {
        shares.push_back(share);
        told += text + "\n";
    };
    const auto done = project.run("RunStudy", {{"study", "first"}}, &progress);
    INFO(done.value.dump(2));
    REQUIRE(done.value["state"] == "ok");
    CHECK(std::ranges::is_sorted(shares));
    CHECK(shares.back() == 1.0);
    CHECK_THAT(told, ContainsSubstring("Meshing") && ContainsSubstring("FEBio") &&
                         ContainsSubstring("converged at time"));
    CHECK(done.value["summary"]["credit"] == "BodyParts3D");
    CHECK(done.value["summary"]["inputs_sha256"].contains("geometry/part.obj"));

    const auto item = project.session.find(done.value["run"].get<std::string>()).value();
    CHECK(item.kind == "run");
    CHECK(item.state == "ok");
    CHECK(Json(item.parent) == made.value["item"]);
    CHECK(fs::is_regular_file(project.folder() / item.file / "result.vtu"));
    const auto listed = project.run("ListRuns", Json::object());
    CHECK(listed.value["runs"].size() == 1);
}

TEST_CASE("wrong names for a new study are refused", "[engine]") {
    Project project("FJ3365", "femur");
    const auto code = [&](const Json& inputs) {
        const auto result = project.session.execute({"NewStudy", inputs});
        return result ? std::string("ok") : result.problem().code;
    };
    CHECK(code({{"name", "../first"}, {"part", project.part}}) == "E-INPUT");
    CHECK(code({{"name", "first"}, {"part", "tibia"}}) == "E-NOTFOUND");
    CHECK(code({{"name", "first"}, {"part", project.part}}) == "ok");
    CHECK(code({{"name", "first"}, {"part", project.part}}) == "E-INPUT");  // never written over
    CHECK(code({{"name", "second"}, {"part", "first"}}) == "E-INPUT");      // a study is not a part
}

TEST_CASE("a shape with holes stops a run until it is allowed", "[engine][febio][ftetwild]") {
    const tests::EngineFolder engine;
    Project project("FJ3365", "femur");
    {
        // One triangle is taken out, so the skin has a hole.
        const auto path = project.folder() / "geometry/part.obj";
        auto text = files::read_all(path).value();
        const auto last = text.rfind("\nf ");
        REQUIRE(last != std::string::npos);
        REQUIRE(files::write_safely(path, text.substr(0, last + 1)).ok());
    }
    project.run("NewStudy", {{"name", "press"}, {"part", project.part}});
    project.make_quick("press", "20 mm");
    const auto checked = project.run("CheckStudy", {{"study", "press"}});
    std::vector<Problem> of_shape;  // beside the note that files were changed outside the project
    std::ranges::copy_if(checked.warnings, std::back_inserter(of_shape),
                         [](const Problem& one) { return one.code == "E-SHAPE"; });
    REQUIRE(of_shape.size() == 1);
    CHECK(checked.value["problems"].size() == 1);
    CHECK_THAT(of_shape[0].fix, ContainsSubstring("A run stops here"));

    const auto refused = project.session.execute({"RunStudy", {{"study", "press"}}});
    REQUIRE_FALSE(refused.ok());
    CHECK(refused.problem().code == "E-SHAPE");
    CHECK_THAT(refused.problem().fix, ContainsSubstring("allow_holes"));
    CHECK(project.run("ListRuns", Json::object()).value["runs"].empty());

    const auto done = project.run("RunStudy", {{"study", "press"}, {"allow_holes", true}});
    CHECK(done.value["state"] == "ok");
    CHECK_THAT(done.value["summary"]["warnings"].dump(), ContainsSubstring("open edges"));
}

TEST_CASE("a run goes on when nobody watches, and can be stopped", "[engine][febio][ftetwild]") {
    const tests::EngineFolder engine;
    Project project("FJ3365", "femur");
    project.run("NewStudy", {{"name", "long"}, {"part", project.part}});
    project.make_quick("long", "3 mm");
    const auto first = project.run("RunStudy", {{"study", "long"}, {"wait", false}});
    const auto second = project.run("RunStudy", {{"study", "long"}, {"wait", false}});
    const auto state = [&](const Result& run) {
        return project.session.find(run.value["run"].get<std::string>()).value().state;
    };
    CHECK(state(first) == "running");
    const auto listed = project.run("ListRuns", Json::object()).value["runs"];
    REQUIRE(listed.size() == 2);
    CHECK(listed[1]["state"] == "waiting");

    Progress leaves;
    leaves.stop = true;
    CHECK(project.run("WatchRun", {{"run", first.value["run"]}}, &leaves).value["state"] == "running");

    CHECK(project.run("StopRun", {{"run", first.value["run"]}}).value["state"] == "stopped");
    CHECK(state(first) == "failed");
    CHECK(project.run("StopRun", {{"run", second.value["run"]}}).value["state"] == "stopped");
    const auto again = project.run("WatchRun", {{"run", first.value["run"]}});
    CHECK(again.value["error"]["text"] == "The run was stopped");

    // The ends of the two runs were noted by themselves, so one step back takes out the second run, and one
    // forward gives everything again.
    const auto text = [&] { return files::read_all(project.folder() / "project.yaml").value(); };
    const auto finished = text();
    REQUIRE(project.session.undo().ok());
    CHECK_FALSE(project.session.find(second.value["run"].get<std::string>()).ok());
    CHECK(state(first) == "running");
    CHECK(project.run("ListRuns", Json::object()).value["runs"][0]["state"] == "stopped");
    REQUIRE(project.session.redo().ok());
    CHECK(text() == finished);
}

TEST_CASE("a check reads what is in the project, and not an old file", "[engine]") {
    const tests::EngineFolder engine;
    Project project("FJ3365", "femur");
    project.run("UserSettings", {{"name", "saving.mode"}, {"value", "on_request"}});
    project.run("NewStudy", {{"name", "unsaved"}, {"part", project.part}});
    CHECK_FALSE(fs::exists(project.folder() / "studies/unsaved.yaml"));
    const auto checked = project.run("CheckStudy", {{"study", "unsaved"}});
    CHECK(checked.value["ready"] == true);
    CHECK_THAT(checked.warnings.at(0).text, ContainsSubstring("was saved before this work"));

    // A file from elsewhere is also taken while a project is open.
    const auto other = project.place.path() / "other.yaml";
    REQUIRE(files::write_safely(other, "study: other\n").ok());
    CHECK(project.run("CheckStudy", {{"study", other.string()}}).value["ready"] == false);
    CHECK(project.session.execute({"CheckStudy", {{"study", "no/such.yaml"}}}).problem().code ==
          "E-NOTFOUND");
}

TEST_CASE("a run uses the settings of the solver that the project changed", "[engine][febio][ftetwild]") {
    const tests::EngineFolder engine;
    Project project("FJ3365", "femur");
    project.run("NewStudy", {{"name", "press"}, {"part", project.part}});
    project.make_quick("press", "20 mm");
    project.run("SetSolverOption", {{"tool", "febio"}, {"name", "solver/solid.dtol"}, {"value", "2e-7"}});
    const auto done = project.run("RunStudy", {{"study", "press"}});
    REQUIRE(done.value["state"] == "ok");
    const auto folder = fs::path(done.value["folder"].get<std::string>());
    CHECK_THAT(files::read_all(folder / "model.feb").value(), ContainsSubstring("<dtol>2e-07</dtol>"));
    CHECK_THAT(files::read_all(folder / "settings.yaml").value(), ContainsSubstring("solver/solid.dtol"));
}

TEST_CASE("Cancel of a run that is waited for stops it", "[engine][febio][ftetwild]") {
    const tests::EngineFolder engine;
    Project project("FJ3365", "femur");
    project.run("NewStudy", {{"name", "long"}, {"part", project.part}});
    project.make_quick("long", "3 mm");
    Progress progress;
    progress.tell = [&](double, const std::string&) { progress.stop = true; };
    CHECK(project.run("RunStudy", {{"study", "long"}}, &progress).value["state"] == "stopped");
}

TEST_CASE("a study file without a project is checked and run", "[engine][febio][ftetwild]") {
    const tests::EngineFolder engine;
    const files::ScratchFolder place;
    auto text = files::read_all(fs::path(MATRIX_SOURCE_FOLDER) / "examples/femur-stance.yaml").value();
    text.replace(text.find("size: 6 mm"), 10, "size: 20 mm");
    ::setenv("MATRIX_ANATOMY", tests::anatomy_folder().c_str(), 1);
    REQUIRE(files::write_safely(place.path() / "stance.yaml", text).ok());
    Project other("FJ3365", "femur");  // only so that the commands are there
    Session session("test");
    const auto study = (place.path() / "stance.yaml").string();
    const auto checked = session.execute({"CheckStudy", {{"study", study}}});
    REQUIRE(checked.ok());
    CHECK(checked.value().value["ready"] == true);
    const auto folder = (place.path() / "out").string();
    const auto done = session.execute({"RunStudy", {{"study", study}, {"folder", folder}, {"cores", 1}}});
    REQUIRE(done.ok());
    CHECK(done.value().value["state"] == "ok");
    CHECK(done.value().value["run"].is_null());
    CHECK(done.value().value["summary"]["computer"]["cores_used"] == 1);
    const auto listed = session.execute({"ListRuns", Json::object()});
    CHECK(listed.value().value["runs"][0]["folder"] == folder);
    CHECK(session.execute({"CheckStudy", {{"study", "no/such.yaml"}}}).problem().code == "E-NOTFOUND");
}

TEST_CASE("mistakes of a study are named when it is run", "[engine]") {
    const tests::EngineFolder engine;
    Project project("FJ3365", "femur");
    project.run("NewStudy", {{"name", "wrong"}, {"part", project.part}});
    project.make_quick("wrong", "5");
    CHECK(project.run("CheckStudy", {{"study", "wrong"}}).value["ready"] == false);
    CHECK(project.session.execute({"RunStudy", {{"study", "wrong"}, {"cores", 0}}}).problem().code ==
          "E-INPUT");
    const auto refused = project.session.execute({"RunStudy", {{"study", "wrong"}}});
    REQUIRE_FALSE(refused.ok());
    CHECK(refused.problem().code == "E-CHECK");
    CHECK_THAT(refused.problem().text, ContainsSubstring("mesh.size"));
}
