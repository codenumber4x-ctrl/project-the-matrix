#include <filesystem>
#include <optional>
#include <thread>

#include "adapters/febio/febio.hpp"
#include "core/files/scratch.hpp"
#include "core/geometry/mesh/select.hpp"
#include "tests/mesh_of.hpp"

namespace fs = std::filesystem;
using namespace matrix;
using namespace std::chrono_literals;
using Clock = std::chrono::steady_clock;

namespace {

/// Numbers of the processes that work in `folder`.
std::vector<std::string> running_in(const fs::path& folder) {
    std::vector<std::string> found;
    for (const auto& process : fs::directory_iterator("/proc")) {
        std::error_code gone;
        if (fs::read_symlink(process.path() / "cwd", gone) == folder) {
            found.push_back(process.path().filename().string());
        }
    }
    return found;
}

/// The femur pressed from above, with its low end held.
febio::Model pressed_femur() {
    febio::Model model;
    model.mesh = tests::mesh_of(tests::body_part("FJ3365"), 15.0, 1.5);
    model.material = {.youngs_modulus_Pa = 19.9e9, .poisson_ratio = 0.3, .density_kg_m3 = 1900.0};
    const auto axis = geometry::long_axis(model.mesh.points);
    const auto low = geometry::select_along(model.mesh.points, axis, 0.0, 0.05);
    model.moves.push_back({low, std::vector<geometry::Point>(low.size())});
    model.loads.push_back({geometry::select_along(model.mesh.points, axis, 0.96, 1.0), {{0.0, 0.0, -684.0}}});
    model.steps = 60;
    return model;
}

}  // namespace

// Part of TST-RUN-104: a study file cannot ask for saved moments yet, so the adapter is asked.
TEST_CASE("part of TST-RUN-104: after a cancel during a step, all programs end and saved moments open",
          "[febio]") {
    const auto model = pressed_femur();
    const files::ScratchFolder folder, whole;
    std::optional<Outcome<std::vector<febio::Results>>> stopped;
    std::jthread run([&] { stopped = febio::solve_over_time(model, folder.path(), 300s); });
    const auto begin = Clock::now();
    while (febio::saved_moments(model, folder.path()).size() < 3 && Clock::now() - begin < 60s) {
        std::this_thread::sleep_for(20ms);
    }
    CHECK_FALSE(running_in(folder.path()).empty());
    const auto asked = Clock::now();
    engine::end_programs();
    run.join();
    while (!running_in(folder.path()).empty() && Clock::now() - asked < 10s) std::this_thread::sleep_for(5ms);
    CHECK(running_in(folder.path()).empty());
    CHECK(Clock::now() - asked < 10s);
    REQUIRE_FALSE(stopped->ok());
    CHECK(stopped->problem().code == "E-TOOL");

    // The saved moments are those of a run that nobody stopped, at the same times.
    const auto moments = febio::saved_moments(model, folder.path());
    REQUIRE(moments.size() >= 3);
    REQUIRE(moments.size() < static_cast<std::size_t>(model.steps));
    const auto results = febio::solve_over_time(model, whole.path(), 300s);
    REQUIRE(results.ok());
    const auto all = febio::saved_moments(model, whole.path());
    REQUIRE(all.size() >= static_cast<std::size_t>(model.steps));
    CHECK(all.back().move_m == results.value().back().move_m);
    CHECK(all.back().stress_Pa == results.value().back().stress_Pa);
    double largest = 0.0, difference = 0.0;
    for (std::size_t n = 0; n < moments.size(); ++n) {
        REQUIRE(moments[n].time_s == all[n].time_s);
        for (std::size_t i = 0; i < model.mesh.points.size(); ++i) {
            largest = std::max(largest, geometry::length(all[n].move_m[i]));
            difference = std::max(difference, geometry::length(moments[n].move_m[i] - all[n].move_m[i]));
        }
    }
    CAPTURE(moments.size(), moments.back().time_s, largest, difference);
    CHECK(largest > 0.0);
    CHECK(difference <= 1e-9 * largest);

    // A last moment that was cut, even inside its last number, is left out.
    const auto table = whole.path() / "points.txt";
    fs::resize_file(table, fs::file_size(table) - 2);
    CHECK(febio::saved_moments(model, whole.path()).size() == all.size() - 1);
}
