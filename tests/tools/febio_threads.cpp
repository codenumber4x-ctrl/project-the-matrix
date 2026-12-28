#include <unistd.h>

#include <algorithm>
#include <optional>
#include <sstream>
#include <thread>

#include "adapters/febio/febio.hpp"
#include "core/files/scratch.hpp"
#include "core/geometry/mesh/select.hpp"
#include "tests/mesh_of.hpp"

namespace fs = std::filesystem;
using namespace matrix;
using namespace std::chrono_literals;

namespace {

struct Use {
    std::size_t threads = 0;  ///< that exist
    std::size_t busy = 0;     ///< of them, working or waiting for a free core
    double cpu_s = 0.0;       ///< used so far
};

/// From /proc/PROCESS/task/THREAD/stat: field 3 is the state, 14 and 15 are the time used, in ticks.
Use use_of(const fs::path& process) {
    Use use;
    std::error_code gone;
    for (const auto& thread : fs::directory_iterator(process / "task", gone)) {
        std::ifstream file(thread.path() / "stat");
        const std::string line(std::istreambuf_iterator<char>(file), {});
        std::istringstream rest(line.substr(std::min(line.rfind(')') + 1, line.size())));
        std::string state, skipped;
        double user = 0.0, system = 0.0;
        rest >> state;
        for (int field = 4; field < 14; ++field) rest >> skipped;
        if (!(rest >> user >> system)) continue;  // ended meanwhile
        ++use.threads;
        use.busy += state == "R";
        use.cpu_s += (user + system) / static_cast<double>(::sysconf(_SC_CLK_TCK));
    }
    return use;
}

std::optional<fs::path> process_in(const fs::path& folder) {
    for (const auto& process : fs::directory_iterator("/proc")) {
        std::error_code gone;
        if (fs::read_symlink(process.path() / "cwd", gone) == folder) return process.path();
    }
    return std::nullopt;
}

}  // namespace

TEST_CASE("TST-ADP-106: FEBio with a limit of two cores never uses more", "[febio]") {
    if (std::thread::hardware_concurrency() < 3) SKIP("Needs a computer with three cores or more");
    febio::Model model;
    model.mesh = tests::mesh_of(tests::body_part("FJ3365"), 8.0, 0.8);
    model.material = {.youngs_modulus_Pa = 19.9e9, .poisson_ratio = 0.3, .density_kg_m3 = 1900.0};
    const auto axis = geometry::long_axis(model.mesh.points);
    const auto low = geometry::select_along(model.mesh.points, axis, 0.0, 0.05);
    model.moves.push_back({low, std::vector<geometry::Point>(low.size())});
    model.loads.push_back({geometry::select_along(model.mesh.points, axis, 0.96, 1.0), {{0.0, 0.0, -684.0}}});

    model.steps = 4;

    const files::ScratchFolder folder;
    std::optional<Outcome<febio::Results>> results;
    std::jthread run([&] { results = febio::solve(model, folder.path(), 300s, 2); });
    std::optional<fs::path> process;
    while (!process && !results) process = process_in(folder.path());
    REQUIRE(process);
    const auto begin = std::chrono::steady_clock::now();
    Use most;
    int looks = 0, two_busy = 0;
    double wall_s = 0.0;
    for (Use now; (now = use_of(*process)).threads > 0; std::this_thread::sleep_for(2ms)) {
        ++looks;
        two_busy += now.busy == 2;
        most.threads = std::max(most.threads, now.threads);
        most.busy = std::max(most.busy, now.busy);
        if (now.cpu_s > most.cpu_s) {
            most.cpu_s = now.cpu_s;
            wall_s = std::chrono::duration<double>(std::chrono::steady_clock::now() - begin).count();
        }
    }
    run.join();
    REQUIRE(results->ok());
    WARN("Looked " << looks << " times: at most " << most.threads << " threads, " << most.busy
                   << " busy at once, two busy " << two_busy << " times, " << most.cpu_s
                   << " s of processor in " << wall_s << " s");
    CHECK(looks > 100);
    CHECK(two_busy > 0);  // it does use both
    CHECK(most.busy <= 2);
    CHECK(most.threads <= 2);
    CHECK(most.cpu_s <= 2.0 * wall_s + 0.05);  // the system counts in steps of 0.01 s
}
