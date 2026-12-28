// Does the force of each material rise when it is moved further?
#include <catch2/generators/catch_generators.hpp>
#include <format>
#include <functional>

#include "tests/verification/febio_cases.hpp"

namespace {

using namespace matrix;
using namespace matrix::tests;
using Curve = std::function<double(double)>;
using Range = std::array<double, 2>;

constexpr Point fibre{1.0, 0.0, 0.0};

/// Force for each square metre before stretching, with sides that shrink to keep the volume and carry
/// nothing.
double pull(const febio::Material& m, double s) {
    const double side = 1.0 / std::sqrt(s);
    const Stress stress = exact_stress({{{s, 0, 0}, {0, side, 0}, {0, 0, side}}}, m, fibre);
    return (stress[0] - stress[1]) / s;
}

double push_over(const febio::Material& m, double shear) {
    return exact_stress({{{1, 0, 0}, {shear, 1, 0}, {0, 0, 1}}}, m, fibre)[3];
}

/// Where the exact force falls, looked at in very small steps.
std::vector<Range> falls(const Curve& force, double from, double to) {
    std::vector<Range> found;
    constexpr int steps = 100'000;
    bool falling = false;
    for (int i = 1; i <= steps; ++i) {
        const double before = from + (to - from) * (i - 1) / steps, now = from + (to - from) * i / steps;
        const bool falls = force(now) < force(before);
        if (falls && !falling) found.push_back({before, now});
        if (falls) found.back()[1] = now;
        falling = falls;
    }
    return found;
}

}  // namespace

// Unstable ranges are found and put into words here. No window or command shows them yet.
TEST_CASE("part of TST-MAT-102 pull, press, and shear one element of each material",
          "[febio][verification]") {
    febio::Material resting = muscle, active = muscle, firm = muscle, tissue = muscle;
    resting.activation = 0.0;
    resting.passive_stress_Pa = active.passive_stress_Pa = 2e3;
    resting.passive_growth = active.passive_growth = 8.0;
    firm.active_stress_Pa = 20e3;  // less than its other stiffness can carry
    tissue.active_stress_Pa = 0.0;
    const bool keeps_volume = GENERATE(false, true);
    const auto [name, material, unstable] = GENERATE_COPY(
        table<std::string, febio::Material, bool>({{"bone", bone, false},
                                                   {"soft tissue", tissue, false},
                                                   {"resting muscle", resting, false},
                                                   {"active muscle", muscle, true},
                                                   {"active muscle with resting fibres", active, true},
                                                   {"weak active muscle", firm, false}}));
    auto used = material;
    used.keeps_volume = keeps_volume;

    const files::ScratchFolder folder;
    const Range stretches{0.5, 1.5};
    const auto test = febio::test_material(used, coarse_biceps(), stretches, 1.0, folder.path(), limit);
    INFO(name << ": " << (test ? "" : test.problem().text));
    REQUIRE(test);
    double worst = 0.0, largest = 0.0;
    for (const auto& [s, force] : test.value().stretch) {
        worst = std::max(worst, std::abs(force - pull(used, s)));
        largest = std::max(largest, std::abs(force));
    }
    for (const auto& [shear, force] : test.value().shear) {
        worst = std::max(worst, std::abs(force - push_over(used, shear)));
    }
    CHECK(worst < 1e-6 * largest);

    std::vector<std::string> expected;
    const auto add = [&](const std::string& kind, const std::vector<Range>& ranges) {
        for (const auto& r : ranges)
            expected.push_back(std::format("from {0} {1:.2f} to {0} {2:.2f}", kind, r[0], r[1]));
    };
    add("stretch", falls([&](double s) { return pull(used, s); }, stretches[0], stretches[1]));
    add("shear", falls([&](double s) { return push_over(used, s); }, 0.0, 1.0));
    CHECK(expected.empty() != unstable);
    REQUIRE(test.value().unstable.size() == expected.size());
    for (std::size_t i = 0; i < expected.size(); ++i) {
        INFO(test.value().unstable[i].text << " / " << expected[i]);
        CHECK(test.value().unstable[i].text.ends_with(expected[i]));
        WARN(name << ": " << test.value().unstable[i].text);
    }
}
