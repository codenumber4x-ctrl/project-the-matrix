// What the tools say they can do, and tools that a user adds
#include <algorithm>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <set>

#include "adapters/catalogue/catalogue.hpp"
#include "adapters/febio/adapter.hpp"
#include "core/files/atomic_write.hpp"
#include "core/files/yaml.hpp"
#include "tests/anatomy.hpp"
#include "tests/own_folders.hpp"
#include "tests/tool_folder.hpp"

namespace fs = std::filesystem;
using namespace matrix;
using namespace matrix::adapters;
using Catch::Matchers::ContainsSubstring;

namespace {

KnownCatalogue catalogue_for(const std::string& name) {
    const auto tool = find_tool(name);
    REQUIRE(tool);
    const auto known = catalogue_of(*tool.value());
    if (!known) FAIL(known.problem().text);
    return known.value();
}

const fs::path source{MATRIX_SOURCE_FOLDER};

}  // namespace

// 1429 is FEBio's own count for its published program. Ours has three solvers of Intel MKL more.
TEST_CASE("TST-ADP-101 the list of FEBio's features is complete", "[febio][catalogue]") {
    const tests::OwnFolders own;
    const auto known = catalogue_for("febio");
    const std::set<std::string> from_mkl{"pardiso", "pardiso_64", "mkl_dss"};
    std::size_t ours = 0;
    for (const auto& feature : known->features) {
        ours += feature["kind"] == "linear solver" && from_mkl.contains(feature["name"].get<std::string>());
    }
    CHECK(known->features.size() == 1429 + ours);
    CHECK(ours == 3);
    CHECK_THAT(known->version, ContainsSubstring("4.13.0"));

    const auto changed = compare_with_tool(*febio::make_adapter());
    REQUIRE(changed);
    CHECK(changed.value().empty());
}

TEST_CASE("features and settings are found by name, and by words", "[febio][catalogue]") {
    const tests::OwnFolders own;
    const auto known = catalogue_for("febio");
    CHECK(find_feature(*known, "neo-Hookean").value()["kind"] == "material");
    CHECK_THAT(find_feature(*known, "neo-Hokean").problem().text,
               ContainsSubstring("Did you mean \"neo-Hookean\"?"));
    CHECK(find_setting(*known, "neo-Hookean.E").value().name == "material/neo-Hookean.E");
    CHECK(find_setting(*known, "neo-Hookean.EE").problem().code == "E-NOTFOUND");

    const Json all =
        list_features({known}, {.words = "", .kind = "material", .label = "", .from = 0, .count = 5});
    CHECK(all["features"].size() == 5);
    CHECK(all["total"] == std::ranges::count(known->features, "material",
                                             [](const Json& one) { return one["kind"].get<std::string>(); }));
    const Json next =
        list_features({known}, {.words = "", .kind = "material", .label = "", .from = 5, .count = 5});
    CHECK(next["features"][0] != all["features"][4]);
    const Json tested = list_features(
        {known}, {.words = "neo hookean", .kind = "", .label = "Tested", .from = 0, .count = 50});
    REQUIRE(tested["total"] == 1);
    CHECK(tested["features"][0]["name"] == "neo-Hookean");
}

TEST_CASE("typed values become what the setting needs", "[catalogue]") {
    CHECK(read_value({{"name", "a"}, {"type", "number"}}, "1e-6").value() == 1e-6);
    CHECK(read_value({{"name", "a"}, {"type", "number"}}, "much").problem().code == "E-INPUT");
    CHECK(read_value({{"name", "a"}, {"type", "whole"}}, "1.5").problem().code == "E-INPUT");
    CHECK(read_value({{"name", "a"}, {"type", "flag"}}, "yes").value() == true);
    CHECK(read_value({{"name", "a"}, {"type", "3 numbers"}}, "0, 0, 1").value() == Json({0, 0, 1}));
    CHECK(read_value({{"name", "a"}, {"type", "text"}}, "12").value() == "12");
    const Json feature{
        {"settings", {{{"name", "Isosurfaces"}, {"type", "number"}}, {{"name", "Label"}, {"type", "text"}}}}};
    const Json given{{"Isosurfaces", "1e6, 2e6"}, {"Label", "1, 2"}, {"Other", "3"}};
    CHECK(read_values(feature, given).value() ==
          Json({{"Isosurfaces", {1e6, 2e6}}, {"Label", "1, 2"}, {"Other", "3"}}));
    CHECK(read_values(feature, {{"Isosurfaces", "much"}}).problem().code == "E-INPUT");
    const Json choice{{"name", "a"}, {"type", "whole"}, {"choices", {"one", "two"}}};
    CHECK(
        read_value({{"name", "a"}, {"type", "choice"}, {"choices", {"one", "two"}}}, "twoo").problem().code ==
        "E-INPUT");
}

TEST_CASE("each label names a planned test that exists", "[catalogue]") {
    const Json labels =
        yaml::read(files::read_all(source / "adapters/catalogue/labels.yaml").value(), "labels").value();
    std::string code;
    for (const auto& file : fs::recursive_directory_iterator(source / "tests")) {
        if (file.is_regular_file()) code += files::read_all(file.path()).value();
    }
    const tests::OwnFolders own;
    for (const auto& [tool, features] : labels.items()) {
        const auto known = catalogue_for(tool);
        for (const auto& [name, entry] : features.items()) {
            const auto feature = find_feature(*known, name);
            REQUIRE(feature);
            const auto proof = entry["proof"].get<std::string>();
            CHECK(code.find("TEST_CASE(\"" + proof) != std::string::npos);
            CHECK(label_of(tool, feature.value()).proof == proof);
        }
    }
    CHECK(label_of("febio", find_feature(*catalogue_for("febio"), "material/Mooney-Rivlin").value()).name ==
          "Available");
}

TEST_CASE("a user adds a tool with a description alone", "[plugin]") {
    const tests::OwnFolders own;
    const auto linked = link_tool("clang-format", source / "plugins/clang-format");
    if (!linked) FAIL(linked.problem().text);
    CHECK_THAT(linked.value().value["version"].get<std::string>(), ContainsSubstring("clang-format version"));
    const auto known = catalogue_for("clang-format");
    const auto style = find_setting(*known, "format.style");
    REQUIRE(style);
    CHECK_FALSE(style.value().setting["help"].get<std::string>().empty());

    const files::ScratchFolder folder;
    const auto messy = folder.path() / "messy.cpp", tidy = folder.path() / "tidy.cpp";
    REQUIRE(files::write_safely(messy, "int  a( ){return   1 ;}\n"));
    const auto tool = find_tool("clang-format").value();
    Progress nobody;
    const auto feature = find_feature(*known, "format").value();
    const auto done = tool->call({.function = "format",
                                  .values = {{"style", "LLVM"}},
                                  .source = messy.string(),
                                  .target = tidy.string()},
                                 feature, nobody);
    if (!done) FAIL(done.problem().text);
    CHECK(files::read_all(tidy).value() == "int a() { return 1; }\n");
    CHECK(files::read_all(messy).value() == "int  a( ){return   1 ;}\n");

    std::vector<std::string> printed;
    Progress listener;
    listener.tell = [&](double, const std::string& line) { printed.push_back(line); };
    const auto run = tool->run({"--version"}, folder.path(), engine::Seconds(20), listener);
    REQUIRE(run);
    CHECK_THAT(run.value().value["text"].get<std::string>(), ContainsSubstring("clang-format version"));
    CHECK(printed.size() == 1);
    CHECK_FALSE(tool->run({"--no-such-option"}, folder.path(), engine::Seconds(20), nobody));

    REQUIRE(link_tool("clang-format", {}));
    CHECK(find_tool("clang-format").problem().code == "E-NOTFOUND");
}

TEST_CASE("a faulty tool of a user is named, and hides no other", "[plugin][failure]") {
    const tests::OwnFolders own;
    const auto folder = own.path() / "mine";
    fs::create_directories(folder);
    CHECK(link_tool("mine", folder).problem().code == "E-NOTFOUND");
    REQUIRE(files::write_safely(folder / "plugin.yaml", "name: mine\ntool: {program: x}\n"));
    CHECK(link_tool("mine", folder).problem().code == "E-CONFIG");
    CHECK(link_tool("mine", own.path() / "nothing").problem().code == "E-NOTFOUND");
    REQUIRE(files::write_safely(folder / "plugin.yaml",
                                "name: mine\nversion: 1\nadds: [tool]\ntool:\n  does: ends at once\n  "
                                "program: /bin/false\n  ask_version: [--version]\n"));
    CHECK(link_tool("mine", folder).problem().code == "E-VERSION");
    CHECK(link_tool("febio", folder).problem().code == "E-INPUT");
    CHECK(link_tool("febio", "/bin/false").problem().code == "E-VERSION");
    CHECK(linked_program("febio").empty());

    REQUIRE(files::write_safely(folder / "plugin.yaml",
                                "name: mine\nversion: 1\nadds: [tool]\ntool:\n  does: works\n  program: "
                                "/bin/echo\n  ask_version: [\"1.0\"]\n"));
    REQUIRE(link_tool("mine", folder));
    REQUIRE(files::write_safely(folder / "plugin.yaml", "name: [\n"));
    std::vector<Problem> problems;
    CHECK(list_tools(&problems).size() == 5);
    CHECK(problems.size() == 1);
}

TEST_CASE("a copy of the user takes the place of the bundled tool", "[plugin][febio]") {
    const tests::OwnFolders own;
    const auto bundled = febio::make_adapter()->program();
    REQUIRE(bundled);
    const auto copy = own.path() / "febio4";
    fs::create_symlink(bundled.value(), copy);
    const auto linked = link_tool("febio", copy);
    if (!linked) FAIL(linked.problem().text);
    CHECK(linked.value().value["state"] == "own");
    CHECK(febio::make_adapter()->program().value() == copy);
    CHECK(catalogue_for("febio")->features.size() == 1432);
}

TEST_CASE("part of TST-CORE-105: each missing tool says how to get it", "[process]") {
    const files::ScratchFolder empty;
    const tests::ToolFolder set(empty.path() / "tools");
    const tests::OwnFolders own;
    for (const auto& tool : list_tools()) {
        const auto state = state_of(*tool);
        CHECK(state.state == "missing");
        CHECK_THAT(state.fix, ContainsSubstring("pixi"));
        CHECK(catalogue_of(*tool).problem().code == "E-MISSING");
    }
}
