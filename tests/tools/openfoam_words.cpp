#include <catch2/catch_test_macros.hpp>

#include "adapters/openfoam/dictionary.hpp"
#include "adapters/openfoam/read_case.hpp"
#include "adapters/openfoam/run.hpp"

using namespace matrix;
using namespace matrix::openfoam;

TEST_CASE("Settings files of OpenFOAM are read and written without a loss", "[flow]") {
    const std::string text = R"(// a comment
solvers { "(p|p_rgh).*" { solver GAMG; tolerance 1e-7; } }
div(phi,U) bounded Gauss linearUpwind grad(U); /* another */
#includeEtc "caseDicts/meshQualityDict"
sides ( a { type wall; } );
)";
    const auto read = read_entries(text, "x");
    REQUIRE(read.ok());
    CHECK(read.value()["solvers"]["\"(p|p_rgh).*\""]["tolerance"] == "1e-7");
    CHECK(read.value()["div(phi,U)"] == "bounded Gauss linearUpwind grad(U)");
    CHECK(read.value()["#includeEtc"] == "\"caseDicts/meshQualityDict\"");
    const auto again = read_entries(write_entries(read.value()), "x");
    REQUIRE(again.ok());
    CHECK(again.value() == read.value());

    for (const char* bad : {"a { b 1;", "a 1", "}", "a { b 1 }"}) {
        INFO(bad);
        CHECK(read_entries(bad, "x").problem().code == "E-READ");
    }
}

TEST_CASE("The words of the user win over ours, and null takes one away", "[flow]") {
    Json ours{{"a", {{"b", "1"}, {"c", "2"}}}, {"d", "3"}};
    lay_over(ours, {{"a", {{"b", "4"}}}, {"d", nullptr}});
    CHECK(ours == Json{{"a", {{"b", "4"}, {"c", "2"}}}});
}

TEST_CASE("Progress and reasons are found in what OpenFOAM prints", "[flow]") {
    const auto printed = read_messages(
        "Goal = 2\nTime = 0.5\nsmoothSolver:  Solving for Ux, Initial residual = 0.25, Final residual = "
        "1e-9\n"
        "smoothSolver:  Solving for Ux, Initial residual = 0.01, Final\nTime = 1\nTime = 1.");
    CHECK(printed.goal == 2.0);
    REQUIRE(printed.rows.size() == 2);  // the last line is not finished yet
    CHECK(printed.rows[0].values == std::vector<std::pair<std::string, double>>{{"Ux", 0.25}});
    CHECK(reason_in("\n--> FOAM FATAL IO ERROR: (v)\nUnknown ddt type x\n\n    From static y\n") ==
          "Unknown ddt type x");
    CHECK(reason_in("All is well").empty());
}
