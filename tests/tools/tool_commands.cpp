// The commands on tools and results, as the window, the command line, and Python send them
#include <algorithm>
#include <catch2/catch_approx.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "adapters/commands/all_commands.hpp"
#include "core/commands/session.hpp"
#include "tests/own_folders.hpp"
#include "tests/small_run.hpp"
#include "tests/tool_folder.hpp"

namespace fs = std::filesystem;
using namespace matrix;
using Catch::Matchers::ContainsSubstring;

namespace {

/// Settings of the user in a new folder, and one session
struct Desk {
    tests::OwnFolders own;
    Session session{"command line"};
    Desk() { add_all_commands(); }

    Json good(const std::string& name, const Json& inputs) {
        auto done = session.execute({name, inputs});
        if (!done) FAIL(name << ": " << done.problem().code << " " << done.problem().text);
        return done.value().value;
    }
    Problem wrong(const std::string& name, const Json& inputs) {
        const auto done = session.execute({name, inputs});
        REQUIRE_FALSE(done);
        return done.problem();
    }
};

std::string run_folder() {
    static const files::ScratchFolder folder;
    static const fs::path run = [] {
        tests::small_run(folder.path() / "run-1", 700.0);
        return folder.path() / "run-1";
    }();
    return run.string();
}

}  // namespace

TEST_CASE("tools are listed, described, and searched in small answers", "[commands][catalogue]") {
    Desk desk;
    const auto tools = desk.good("ListTools", Json::object())["tools"];
    REQUIRE(tools.size() == 3);
    for (const auto& tool : tools)
        CHECK((tool["state"] == "missing" || !tool["version"].get<std::string>().empty()));

    const auto febio = desk.good("DescribeTool", {{"tool", "febio"}});
    CHECK(febio["total"] == 1432);
    CHECK(febio["features"].size() == 50);
    CHECK(febio.dump().size() < 30'000);
    CHECK(desk.good("DescribeTool", {{"tool", "febio"}, {"count", 100000}})["features"].size() == 200);
    const auto one = desk.good("DescribeTool", {{"tool", "febio"}, {"feature", "neo-Hookean"}});
    CHECK(one["label"] == "Tested");
    CHECK(one["proof"] == "TST-MUS-101");
    CHECK(one["settings"].size() >= 2);
    CHECK_THAT(desk.wrong("DescribeTool", {{"tool", "febo"}}).text,
               ContainsSubstring("Did you mean \"febio\"?"));
    CHECK(desk.good("SearchTools", {{"words", "mooney"}, {"tool", "febio"}})["total"].get<int>() > 0);

    const auto computer = desk.good("CheckComputer", Json::object());
    CHECK(computer["ready"] == true);
    CHECK(computer["shapes"].size() == 2);
    const files::ScratchFolder empty;
    const tests::ToolFolder set(empty.path());
    CHECK(desk.good("CheckComputer", Json::object())["ready"] == false);
}

TEST_CASE("a changed setting is kept in the project until it is given back", "[commands][febio]") {
    Desk desk;
    const auto project = desk.own.path() / "arm.matrix";
    REQUIRE(desk.session.execute({"NewProject", {{"path", project.string()}}}));
    const Json name{{"tool", "febio"}, {"name", "solver/solid.dtol"}};
    CHECK(desk.good("GetOption", name)["changed"] == false);
    const auto standard = desk.good("GetOption", name)["value"];
    Json change = name;
    change["value"] = "1e-6";
    desk.good("SetSolverOption", change);
    CHECK(desk.good("GetOption", name)["value"] == 1e-6);
    CHECK_THAT(files::read_all(project / "tools.yaml").value(), ContainsSubstring("solver/solid.dtol"));
    change["value"] = "small";
    CHECK(desk.wrong("SetSolverOption", change).code == "E-INPUT");

    REQUIRE(desk.session.undo());
    CHECK(desk.good("GetOption", name)["value"] == standard);
    REQUIRE(desk.session.redo());
    desk.good("SetSolverOption", name);
    CHECK(desk.good("GetOption", name)["changed"] == false);
}

TEST_CASE("a tool runs with its own arguments, and says what went wrong", "[commands][febio]") {
    Desk desk;
    const auto told = desk.good("RunTool", {{"tool", "febio"},
                                            {"arguments", {"-info", "-norun", "-noconfig"}},
                                            {"folder", desk.own.path().string()}});
    CHECK(told["exit_code"] == 0);
    CHECK_THAT(told["text"].get<std::string>(), ContainsSubstring("4.13.0"));

    // A task of FEBio is one of its functions.
    const auto model = febio::write_feb(tests::standing_femur(100.0));
    REQUIRE(model);
    const auto file = desk.own.path() / "stand.feb";
    REQUIRE(files::write_safely(file, model.value()));
    desk.good("CallTool", {{"tool", "febio"}, {"function", "task/solve"}, {"source", file.string()}});
    CHECK(fs::exists(desk.own.path() / "points.txt"));
    REQUIRE(files::write_safely(file, "<febio_spec version=\"4.0\"><Nothing/></febio_spec>"));
    CHECK(desk.wrong("CallTool", {{"tool", "febio"}, {"function", "task/solve"}, {"source", file.string()}})
              .code == "E-TOOL");
    CHECK_THAT(desk.wrong("CallTool", {{"tool", "febio"}, {"function", "neo-Hookean"}}).fix,
               ContainsSubstring("raw"));
}

TEST_CASE("TST-TOOL-104 a function that can change files asks first", "[commands][paraview]") {
    Desk desk;
    const auto victim = desk.own.path() / "keep.txt", made = desk.own.path() / "made.csv";
    REQUIRE(files::write_safely(victim, "keep"));
    Json call{{"tool", "paraview"},
              {"function", "ProgrammableFilter"},
              {"source", run_folder() + "/result.vtu"},
              {"values", {{"Script", "import os; os.remove('" + victim.string() + "')"}}}};
    CHECK(desk.wrong("CallTool", call).code == "E-DECLINED");
    CHECK(fs::exists(victim));
    call["yes"] = true;
    desk.good("CallTool", call);
    CHECK_FALSE(fs::exists(victim));

    // Files that exist are not replaced without a yes either.
    REQUIRE(files::write_safely(made, "old"));
    Json table{{"run", run_folder()}, {"field", "movement"}, {"target", made.string()}};
    CHECK(desk.wrong("ReadResult", table).code == "E-DECLINED");
    CHECK(files::read_all(made).value() == "old");
    table["yes"] = true;
    desk.good("ReadResult", table);
    CHECK(files::read_all(made).value().size() > 1000);
}

TEST_CASE("results are read, searched, checked, and drawn by command", "[commands][results]") {
    Desk desk;
    const Json run{{"run", run_folder()}};
    const auto all = desk.good("ReadResult", run);
    CHECK(all["run"] == "run-1");
    CHECK(all["fields"].size() == 5);
    CHECK(all.dump().size() < 5000);
    CHECK(desk.good("ViewFile", {{"file", run_folder() + "/result.vtu"}})["points"] == all["points"]);
    CHECK(desk.good("CheckResult", run)["passed"] == true);
    CHECK(desk.wrong("ReadResult", {{"run", "none"}}).code == "E-NOTFOUND");

    const auto top =
        desk.good("FindValues", {{"run", run_folder()}, {"field", "von Mises stress"}, {"largest", 2}});
    REQUIRE(top["places"].size() == 2);
    const auto element = top["places"][0]["element"];
    const auto same =
        desk.good("ReadResult", {{"run", run_folder()}, {"field", "von Mises stress"}, {"number", element}});
    CHECK(same["values"][0] == top["places"][0]["value"]);
    CHECK(same["largest"]["value"] == top["places"][0]["value"]);
    const auto high = desk.good(
        "FindValues",
        {{"run", run_folder()}, {"field", "von Mises stress"}, {"above", "1 kPa"}, {"below", "1 GPa"}});
    CHECK(high["total"].get<int>() > 100);
    CHECK(desk.wrong("FindValues", {{"run", run_folder()}, {"field", "von Mises stress"}, {"above", "1 mm"}})
              .code == "E-UNIT");

    const auto place = top["places"][0]["place_m"];
    Json here = Json::array();
    for (const auto& one : place) here.push_back(std::format("{} m", one.get<double>()));
    const auto there =
        desk.good("ReadResult", {{"run", run_folder()}, {"field", "von Mises stress"}, {"place", here}});
    CHECK(there["values"][0] == top["places"][0]["value"]);
    CHECK(desk.wrong("ReadResult", {{"run", run_folder()}, {"field", "stress"}, {"place", {"1 mm"}}}).code ==
          "E-INPUT");

    const auto spread =
        desk.good("Plot", {{"run", run_folder()}, {"field", "von Mises stress"}, {"count", 20}});
    long total = 0;
    for (const auto& one : spread["y"][0]["values"]) total += one.get<long>();
    CHECK(total == all["elements"].get<long>());

    const auto picture = desk.own.path() / "bone.png";
    desk.good("SavePicture", {{"run", run_folder()}, {"target", picture.string()}, {"size", "200 x 150"}});
    CHECK(fs::file_size(picture) > 1000);
    CHECK(desk.wrong("SavePicture",
                     {{"run", run_folder()}, {"target", picture.string()}, {"size", "big"}, {"yes", true}})
              .code == "E-INPUT");
}
