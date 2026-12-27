#include <array>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <numbers>

#include "core/units/quantity.hpp"

using namespace matrix::units;
using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinRel;

namespace {

constexpr Dimension kTorque{{2, 1, -2, 0, 0, 0, 0}};
constexpr Dimension kRate{{0, 0, -1, 0, 0, 0, 0}};
constexpr Dimension kHeatTransfer{{0, 1, -3, -1, 0, 0, 0}};

double si(std::string_view text, const Dimension& expected) {
    const auto value = parse_quantity(text, expected);
    INFO(text);
    REQUIRE(value.ok());
    return value.value().si;
}

std::string refused(std::string_view text, const Dimension& expected) {
    const auto value = parse_quantity(text, expected);
    INFO(text);
    REQUIRE_FALSE(value.ok());
    CHECK_FALSE(value.problem().text.empty());
    CHECK_FALSE(value.problem().fix.empty());
    return value.problem().code;
}

}  // namespace

TEST_CASE("TST-CORE-102 every value keeps its unit", "[TST-CORE-102]") {
    for (const auto* text : {"254 mm", "25.4 cm", "0.254 m", "10 inch"}) {
        CHECK_THAT(si(text, kLength), WithinRel(0.254, 1e-12));
    }
    const auto shown = parse_quantity("10 inch", kLength).value();
    CHECK(shown.unit.text == "inch");
    CHECK_THAT(convert(shown, parse_unit("mm").value()).value(), WithinRel(254.0, 1e-12));

    const auto wrong = add(parse_quantity("20 N", kForce).value(), parse_quantity("3 mm", kLength).value());
    REQUIRE_FALSE(wrong.ok());
    CHECK(wrong.problem().code == "E-UNIT");
    CHECK_THAT(wrong.problem().text, ContainsSubstring("N") && ContainsSubstring("mm"));
}

TEST_CASE("units in daily use", "[units]") {
    CHECK_THAT(si("350 kPa", kPressure), WithinRel(350e3, 1e-12));
    CHECK_THAT(si("2.5 N*m", kTorque), WithinRel(2.5, 1e-12));
    CHECK_THAT(si("1060 kg/m^3", kDensity), WithinRel(1060.0, 1e-12));
    CHECK_THAT(si("1.06 g/cm^3", kDensity), WithinRel(1060.0, 1e-12));
    CHECK_THAT(si("10 1/s", kRate), WithinRel(10.0, 1e-12));
    CHECK_THAT(si("37 degC", kTemperature), WithinRel(310.15, 1e-12));
    CHECK_THAT(si("98.6 degF", kTemperature), WithinRel(310.15, 1e-12));
    CHECK_THAT(si("25 W/m^2/K", kHeatTransfer), WithinRel(25.0, 1e-12));
    CHECK_THAT(si("25 W/m^2/degC", kHeatTransfer), WithinRel(25.0, 1e-12));
    CHECK_THAT(si("30 %", kNone), WithinRel(0.3, 1e-12));
    CHECK_THAT(si("180 deg", kNone), WithinRel(std::numbers::pi, 1e-12));
    CHECK_THAT(si("0.5", kNone), WithinRel(0.5, 1e-12));
    CHECK_THAT(si("+1.5e-3m", kLength), WithinRel(1.5e-3, 1e-12));
    CHECK_THAT(si("-2 mm", kLength), WithinRel(-2e-3, 1e-12));
    CHECK_THAT(si("1 psi", kPressure), WithinRel(6894.757293168361, 1e-12));
    CHECK_THAT(si("2 min", kTime), WithinRel(120.0, 1e-12));
}

TEST_CASE("a value can be shown in another unit of the same kind only", "[units]") {
    const auto body = parse_quantity("37 degC", kTemperature).value();
    CHECK_THAT(convert(body, parse_unit("degF").value()).value(), WithinRel(98.6, 1e-12));
    CHECK_THAT(convert(body, parse_unit("K").value()).value(), WithinRel(310.15, 1e-12));
    const auto wrong = convert(body, parse_unit("mm").value());
    REQUIRE_FALSE(wrong.ok());
    CHECK_THAT(wrong.problem().text, ContainsSubstring("degC") && ContainsSubstring("mm"));
}

TEST_CASE("sums keep the first unit and refuse two absolute temperatures", "[units]") {
    const auto sum = add(parse_quantity("1 cm", kLength).value(), parse_quantity("5 mm", kLength).value());
    REQUIRE(sum.ok());
    CHECK_THAT(sum.value().si, WithinRel(0.015, 1e-12));
    CHECK(sum.value().unit.text == "cm");

    const auto body = parse_quantity("37 degC", kTemperature).value();
    CHECK_THAT(add(body, parse_quantity("2 K", kTemperature).value()).value().si, WithinRel(312.15, 1e-12));
    CHECK_FALSE(add(body, body).ok());  // 74 degC is not twice as warm
}

TEST_CASE("text that is not a value is refused", "[units]") {
    for (const auto* text : {"", "   ", "mm", "abc", "nan mm", "inf mm", "1e999 mm", "+-5 mm", "--5 mm"}) {
        CHECK(refused(text, kLength) == "E-INPUT");
    }
    for (const auto* text :
         {"5", "5 kN", "5 furlong", "5 mm^", "5 mm^x", "5 m/", "5 *m", "5 m m", "5 mm^99", "1,5 mm"}) {
        CHECK(refused(text, kLength) == "E-UNIT");
    }
    CHECK(refused("20 mm", kForce) == "E-UNIT");
}
