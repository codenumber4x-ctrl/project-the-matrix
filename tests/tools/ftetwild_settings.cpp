#include <catch2/matchers/catch_matchers_string.hpp>
#include <chrono>
#include <set>
#include <sstream>
#include <thread>

#include "core/files/scratch.hpp"
#include "core/geometry/mesh/quality.hpp"
#include "tests/mesh_of.hpp"

using namespace matrix;
using Catch::Matchers::ContainsSubstring;

namespace {

Outcome<geometry::Mesh> femur_with(std::map<std::string, std::string> own) {
    static const auto bone = tests::body_part("FJ3365");
    return ftetwild::mesh(bone, {.size_m = 0.015, .max_move_m = 0.0015, .own = std::move(own)});
}

}  // namespace

TEST_CASE("every setting that fTetWild lists is known here", "[ftetwild]") {
    const auto program = engine::find_tool("ftetwild", "FloatTetwild_bin");
    REQUIRE(program);
    const files::ScratchFolder folder;
    REQUIRE(engine::run_program({program.value().string(), "--help"}, folder.path(),
                                folder.path() / "help.txt", engine::Seconds(20)));
    std::istringstream help(files::read_all(folder.path() / "help.txt").value());
    std::set<std::string> known;
    for (const auto& setting : ftetwild::info().settings) known.insert(setting.name);
    std::size_t found = 0;
    for (std::string line; std::getline(help, line);) {
        const auto start = line.find("--");
        if (start == std::string::npos || start > 10) continue;  // else it is a word in an explanation
        const auto name = line.substr(start + 2, line.find_first_of(" ", start) - start - 2);
        if (name == "help") continue;
        CAPTURE(name);
        ++found;
        if (known.contains(name)) continue;
        // The others are refused with the reason, before anything is started.
        const auto refused = femur_with({{name, "1"}});
        REQUIRE_FALSE(refused);
        CHECK(refused.problem().code == "E-INPUT");
        CHECK_THAT(refused.problem().text, ContainsSubstring("set by the platform"));
    }
    CHECK(found >= 30);
}

TEST_CASE("settings reach fTetWild", "[ftetwild]") {
    const auto standard = femur_with({}), coarse = femur_with({{"coarsen", "true"}, {"stop-energy", "20"}});
    REQUIRE(standard);
    REQUIRE(coarse);
    CHECK(static_cast<double>(coarse.value().tets.size()) <
          0.8 * static_cast<double>(standard.value().tets.size()));
    CHECK(femur_with({{"no-such", "1"}}).problem().code == "E-INPUT");
    CHECK(femur_with({{"coarsen", "maybe"}}).problem().code == "E-INPUT");
    const auto wrong = femur_with({{"max-its", "many"}});
    REQUIRE_FALSE(wrong);
    CHECK(wrong.problem().code == "E-MESH");
    CHECK_THAT(wrong.problem().text, ContainsSubstring("max-its"));  // its own words are passed on
}

TEST_CASE("one job is stopped, and others go on", "[ftetwild][process]") {
    std::atomic<bool> stop{false};
    const auto bone = tests::body_part("FJ3365");
    std::jthread later([&] {
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
        stop = true;
    });
    Outcome<geometry::Mesh> other = Problem{};
    std::jthread beside([&] { other = femur_with({}); });
    const auto start = std::chrono::steady_clock::now();
    const auto stopped = ftetwild::mesh(bone, {.size_m = 0.001, .max_move_m = 0.0001, .stop = &stop});
    REQUIRE_FALSE(stopped);
    CHECK(stopped.problem().code == "E-TOOL");
    CHECK(std::chrono::steady_clock::now() - start < std::chrono::seconds(5));
    beside.join();
    CHECK(other.ok());
}
