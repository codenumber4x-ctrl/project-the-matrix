#include "core/settings/settings.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <fstream>

#include "core/files/fingerprint.hpp"
#include "core/logs/log.hpp"
#include "core/project/project_io.hpp"
#include "core/security/trust.hpp"
#include "tests/project_of_test.hpp"

using namespace matrix;
using namespace matrix::tests;
using Catch::Matchers::ContainsSubstring;
namespace fs = std::filesystem;

TEST_CASE("the examples of the standard give their fingerprints", "[files]") {
    // https://csrc.nist.gov/projects/cryptographic-standards-and-guidelines/example-values
    CHECK(files::fingerprint_of("abc") == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    CHECK(files::fingerprint_of("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq") ==
          "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
    CHECK(files::fingerprint_of("") == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    CHECK(files::fingerprint_of(std::string(1'000'000, 'a')) ==
          "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0");
    // A file is read in pieces, and must give the same as its text.
    const files::ScratchFolder folder;
    const auto size = GENERATE(as<std::size_t>(), 0, 63, 64, 1 << 20, (1 << 20) + 57, 3'000'000);
    const std::string text(size, 'x');
    std::ofstream(folder.path() / "file") << text;
    CHECK(files::fingerprint(folder.path() / "file").value() == files::fingerprint_of(text));
    CHECK(files::fingerprint(folder.path() / "none").problem().code == "E-READ");
}

TEST_CASE("TST-SET-102: the last level wins, and says which it is", "[settings]") {
    const ConfigFolder config;
    settings::Levels levels;
    const auto check = [&](const Json& value, const std::string& level) {
        const auto setting = settings::read_setting("saving.copy_every", levels).value();
        CHECK(setting.value == value);
        CHECK(setting.level == level);
        CHECK(settings::combined(levels).value()["saving.copy_every"] == value);
    };
    check(2, "default");
    REQUIRE(settings::write_setting("saving.copy_every", 3).ok());
    check(3, "user");
    levels.project["saving.copy_every"] = 4;
    check(4, "project");
    levels.study["saving.copy_every"] = 5;
    check(5, "study");
    levels.command_line["saving.copy_every"] = 6;
    check(6, "command line");
}

// Part of TST-SET-101: the window is tested with the window.
TEST_CASE("part of TST-SET-101: settings are found, changed, reset, and moved", "[settings]") {
    ProjectOfTest project;
    const auto all = project.run("UserSettings")["settings"];
    CHECK(all.size() == settings::list_settings().size());
    const auto found = project.run("UserSettings", {{"search", "automatic copies minutes"}})["settings"];
    REQUIRE(found.size() == 1);
    CHECK(found[0]["name"] == "saving.copy_every");
    project.run("UserSettings", {{"name", "saving.copy_every"}, {"value", "7"}});
    project.run("UserSettings", {{"name", "appearance.theme"}, {"value", "light"}});
    project.run("UserSettings", {{"name", "window.layout"}, {"value", {{"left", 200}}}});
    CHECK(project.run("UserSettings", {{"name", "window.layout"}})["value"]["left"] == 200);
    CHECK(project.run("UserSettings", {{"changed", true}})["settings"].size() ==
          2);  // without the trusted folder
    CHECK(project.refused("UserSettings", {{"name", "saving.mode"}, {"value", "never"}}).code == "E-INPUT");
    CHECK_THAT(project.refused("UserSettings", {{"name", "saving.mod"}, {"value", "x"}}).text,
               ContainsSubstring("Did you mean \"saving.mode\"?"));

    const auto file = (project.config.path() / "mine.yaml").string();
    project.run("UserSettings", {{"export", file}});
    const auto text = files::read_all(file).value();
    CHECK(text == "appearance.theme: light\nsaving.copy_every: 7\nwindow.layout: {left: 200}\n");
    project.run("UserSettings", {{"name", "saving.copy_every"}, {"reset", true}});
    CHECK(settings::value_of("saving.copy_every") == 2);
    project.run("UserSettings", {{"reset", true}});
    CHECK(settings::value_of("appearance.theme") == "dark");
    std::ofstream(file, std::ios::app) << "colour.of.moon: blue\nprivacy.trusted_folders: [/]\n";
    project.run("UserSettings", {{"import", file}});
    CHECK(project.warnings.size() == 2);
    CHECK(settings::value_of("saving.copy_every") == 7);
    CHECK_FALSE(is_trusted("/etc"));
}

TEST_CASE("a damaged settings file is named, and the program goes on", "[settings]") {
    ProjectOfTest project;
    std::ofstream(settings::config_folder() / "settings.yaml") << "saving.mode: automatic\nx: [\n";
    const auto problem = project.refused("UserSettings", {{"name", "saving.mode"}});
    CHECK(problem.code == "E-CONFIG");
    CHECK_THAT(problem.text, ContainsSubstring("settings.yaml, line 3"));
    CHECK_FALSE(settings::write_setting("saving.mode", "automatic").ok());  // it would lose the user's text
    project.put({{"name", "biceps"}});
}

TEST_CASE("a project from someone else is not trusted until the user says so", "[security]") {
    ProjectOfTest project;
    CHECK(is_trusted(project.folder()));  // made here
    project.session.close();
    const auto other = project.config.path() / "from-lab.matrix";
    fs::copy(project.folder(), other, fs::copy_options::recursive);
    CHECK_FALSE(is_trusted(other));
    CHECK_FALSE(is_trusted(project.folder().string() + "-2"));
    const auto opened = project.run("OpenProject", {{"path", other.string()}});
    CHECK(opened["trusted"] == false);
    CHECK(project.warnings.size() == 1);
    project.run("TrustProject");
    CHECK(is_trusted(other));
    CHECK(is_trusted(other / "plugins"));
    fs::create_directory_symlink(project.config.path(), other / "link");
    CHECK_FALSE(is_trusted(other / "link"));
    project.run("TrustProject", {{"trusted", "no"}});
    CHECK_FALSE(is_trusted(other));
    project.run("UserSettings", {{"name", "privacy.new_projects"}, {"value", "never"}});
    CHECK(project.refused("TrustProject").code == "E-DECLINED");
}

TEST_CASE("logs tell what was done, but no names or values", "[logs]") {
    ProjectOfTest project;
    project.put({{"name", "secret arm"}});
    project.refused("RenameItem", {{"item", "secret arm"}, {"name", ""}});
    const auto target = project.config.path() / "logs.txt";
    REQUIRE(collect_logs("2000-01-01", target).ok());
    const auto text = files::read_all(target).value();
    CHECK_THAT(text, ContainsSubstring("info commands: PutItem done"));
    CHECK_THAT(text, ContainsSubstring("FAULT commands: RenameItem E-INPUT"));
    CHECK_THAT(text, !ContainsSubstring("secret"));
    CHECK(collect_logs("2999-01-01", target).ok());
    CHECK(files::read_all(target).value().empty());

    const auto folder = settings::state_folder() / "logs";
    std::ofstream(folder / "2001-01-01.log") << "old\n";
    std::ofstream(folder / "2999-01-01.log") << std::string(1000, 'x');
    clean_logs(30, 5000);
    CHECK_FALSE(fs::exists(folder / "2001-01-01.log"));
    CHECK(fs::exists(folder / "2999-01-01.log"));
    clean_logs(30, 500);
    CHECK(fs::is_empty(folder));
}

TEST_CASE("the last projects are remembered, the newest first", "[settings]") {
    ProjectOfTest project;
    const auto second = project.config.path() / "leg.matrix";
    project.run("NewProject", {{"path", second.string()}, {"name", "Right leg"}});
    CHECK(project.session.settings()["name"] == "Right leg");
    CHECK(project::recent_projects() == std::vector<fs::path>{second, project.folder()});
    fs::remove_all(project.folder());
    CHECK(project::recent_projects() == std::vector<fs::path>{second});
    CHECK(project.refused("NewProject", {{"path", second.string()}}).code == "E-INPUT");
    CHECK(project.refused("OpenProject", {{"path", project.folder().string()}}).code == "E-NOTFOUND");
}
