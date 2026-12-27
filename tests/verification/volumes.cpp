#include <catch2/generators/catch_generators.hpp>

#include "core/geometry/repair/find.hpp"
#include "tests/anatomy.hpp"

using namespace matrix;

namespace {

/// Volume by another road: under every triangle stands a column down to height zero.
double volume_from_columns(const geometry::Surface& surface) {
    double sum = 0.0;
    for (const auto& t : surface.triangles) {
        const auto& a = surface.points[static_cast<std::size_t>(t[0])];
        const auto& b = surface.points[static_cast<std::size_t>(t[1])];
        const auto& c = surface.points[static_cast<std::size_t>(t[2])];
        const double shadow = 0.5 * ((b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]));
        sum += shadow * (a[2] + b[2] + c[2]) / 3.0;
    }
    return sum;
}

/// Our volume compared with the one the makers wrote in the file, as a part of it.
double difference(const std::string& id) {
    const auto surface = tests::body_part(id);
    const auto facts = tests::stated_by_makers(id);
    const auto report = geometry::find_problems(surface);
    INFO(id << " " << facts.name);
    CHECK(report.closed());
    CHECK(std::abs(report.volume_m3 / volume_from_columns(surface) - 1.0) < 1e-9);
    return std::abs(report.volume_m3 * 1e6 / facts.volume_cm3 - 1.0);
}

}  // namespace

TEST_CASE("volumes of 14 muscles match the makers' numbers", "[repair]") {
    const std::string id = GENERATE("FJ1486", "FJ1478", "FJ1512", "FJ1480", "FJ1477", "FJ1479", "FJ1433",
                                    "FJ1442", "FJ1441", "FJ1443", "FJ1437", "FJ1436", "FJ1421", "FJ1467");
    INFO(id);
    CHECK(difference(id) < 1e-4);
}

// The makers' numbers for bones belong to a finer surface than the one they publish: the same
// triangles added up in two ways agree, and still differ from the stated number by up to 4.3 %.
TEST_CASE("volumes of 8 bones are near the makers' numbers", "[repair]") {
    const std::string id =
        GENERATE("FJ3365", "FJ3368", "FJ3387", "FJ3391", "FJ3366", "FJ3349", "FJ3384", "FJ3152");
    INFO(id);
    CHECK(difference(id) < 0.05);
}
