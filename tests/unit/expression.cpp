#include "core/units/expression.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <fstream>
#include <numbers>

#include "core/files/scratch.hpp"
#include "core/files/yaml.hpp"
#include "core/project/parameters.hpp"

using namespace matrix;
using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinRel;

namespace {

const Json kParameters = {{"hand_load", {{"value", "20 N"}}},
                          {"arm_length", {{"value", "282 mm"}}},
                          {"elbow_torque", {{"value", "hand_load * arm_length"}}},
                          {"count", {{"value", 3}}}};

}  // namespace

TEST_CASE("formulas give the value worked out by hand", "[expression]") {
    const auto [text, si, unit] =
        GENERATE(table<std::string, double, std::string>({{"20 N", 20, "N"},
                                                          {"1.5 mm", 0.0015, "m"},
                                                          {"30N/cm2", 300'000, "Pa"},
                                                          {"30 N/cm²", 300'000, "Pa"},
                                                          {"elbow_torque", 5.64, "N*m"},
                                                          {"2 * hand_load", 40, "N"},
                                                          {"hand_load/(2 cm)^2", 50'000, "Pa"},
                                                          {"hand_load / count", 20.0 / 3, "N"},
                                                          {"-hand_load + 5 N", -15, "N"},
                                                          {"2 + 3 * 4 ^ 2", 50, ""},
                                                          {"-2 ^ 2", -4, ""},
                                                          {"(2 + 3) * 4", 20, ""},
                                                          {"10 - 4 - 3", 3, ""},
                                                          {"24 / 4 / 2", 3, ""},
                                                          {"sqrt(9 m^2) + 1 m", 4, "m"},
                                                          {"max(1 mm, 2 cm, 5 mm)", 0.02, "m"},
                                                          {"min(1 mm, 2 cm)", 0.001, "m"},
                                                          {"abs(-3 N)", 3, "N"},
                                                          {"sin(30 deg)", 0.5, ""},
                                                          {"cos(pi)", -1, ""},
                                                          {"exp(log(7))", 7, ""},
                                                          {"50 %", 0.5, ""},
                                                          {"10 kg / 2 L", 5000, "kg/m^3"},
                                                          {"1 / 4 s", 0.25, "1/s"},
                                                          {"20 degC", 293.15, "K"},
                                                          {"-5 degC", 268.15, "K"},
                                                          {"37 degC - 20 degC", 17, "K"},
                                                          {"20 degC + 5 K", 298.15, "K"},
                                                          {"5 W/(m^2*K)", 5, "kg/s^3/K"}}));
    CAPTURE(text);
    const auto value = project::evaluate(text, kParameters);
    REQUIRE(value.ok());
    CHECK_THAT(value.value().si, WithinRel(si, 1e-12));
    CHECK(units::si_unit(value.value().unit.dimension) == unit);
}

// Part of TST-EDIT-106: a circle and a wrong unit. The sweep and the fit follow with their tools.
TEST_CASE("part of TST-EDIT-106: units that do not fit and circles are refused", "[expression]") {
    const auto [text, code, words] = GENERATE(table<std::string, std::string, std::string>(
        {{"hand_load + arm_length", "E-UNIT", "cannot be added"},
         {"max(1 N, 1 m)", "E-UNIT", "cannot be compared"},
         {"sqrt(2 N)", "E-UNIT", "power"},
         {"sin(2 m)", "E-UNIT", "without a unit"},
         {"2 ^ hand_load", "E-UNIT", "without a unit"},
         {"2 * 20 degC", "E-UNIT", "cannot be multiplied"},
         {"3 qq", "E-UNIT", "\"qq\""},
         {"hand_laod * 2", "E-INPUT", "Did you mean \"hand_load\"?"},
         {"2 *", "E-INPUT", "not a value"},
         {"(2", "E-INPUT", "not a value"},
         {"2)", "E-INPUT", "not a value"},
         {"", "E-INPUT", "not a value"},
         {"1 N / 0", "E-INPUT", "no usable number"},
         {std::string(5000, '('), "E-INPUT", "not a value"}}));
    CAPTURE(text);
    const auto value = project::evaluate(text, kParameters);
    REQUIRE_FALSE(value.ok());
    CHECK(value.problem().code == code);
    CHECK_THAT(value.problem().text, ContainsSubstring(words));

    const Json circle = {
        {"one", {{"value", "2 * two"}}}, {"two", {{"value", "three"}}}, {"three", {{"value", "one"}}}};
    const auto round = project::evaluate("one", circle);
    REQUIRE_FALSE(round.ok());
    CHECK(round.problem().code == "E-INPUT");
    CHECK_THAT(round.problem().text, ContainsSubstring("one uses two uses three uses one"));
}

TEST_CASE("names in a formula are found, and units are not names", "[expression]") {
    CHECK(units::names_in("2 * hand_load + 5 N/mm^2 * area - sqrt(area)") ==
          std::vector<std::string>{"hand_load", "area"});
    CHECK(units::names_in("the right arm").empty());
    CHECK(units::names_in("a / (b - b)") == std::vector<std::string>{"a", "b"});
    CHECK(units::is_free_name("hand_load"));
    for (const char* taken : {"mm", "N", "sin", "pi", "2x", "", "a b", "cm2"}) {
        CAPTURE(taken);
        CHECK_FALSE(units::is_free_name(taken));
    }
    CHECK(units::dimension_of("20 N / 2 m^2", [](const auto&) { return Problem{}; }).value() ==
          units::kPressure);
    CHECK(units::dimension_named("pressure") == units::kPressure);
    CHECK_FALSE(units::dimension_named("colour"));
}

TEST_CASE("a table of parameters is read, and its mistakes are named", "[expression]") {
    const files::ScratchFolder folder;
    const auto path = folder.path() / "table.csv";
    std::ofstream(path)
        << "name,value,unit,meaning\r\nhand_load,20,N,\"Weight, in the hand\"\r\n\r\nratio,0.5,,\r\n";
    const auto table = project::load_table(path);
    REQUIRE(table.ok());
    REQUIRE(table.value().size() == 2);
    CHECK(table.value()[0].text == "20 N");
    CHECK(table.value()[0].meaning == "Weight, in the hand");
    CHECK(table.value()[1].text == "0.5");
    std::ofstream(path) << "name,value\na,1\nb,1,2\n";
    CHECK_THAT(project::load_table(path).problem().text, ContainsSubstring("line 3"));
    std::ofstream(path) << "a,1\n";
    CHECK(project::load_table(path).problem().code == "E-READ");
}
