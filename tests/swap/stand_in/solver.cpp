// A tiny solver, only for tests. It moves the points of each region as the study says, and nothing else. Like
// a real one, it is a program of its own that writes one moment after the other, says how far it is, and can
// be stopped, killed, and started again.
#include "adapters/contract/solver.hpp"

#include <algorithm>
#include <format>
#include <sstream>

#include "core/files/atomic_write.hpp"
#include "engine/process/process.hpp"

namespace matrix::adapters {
namespace {

namespace fs = std::filesystem;

constexpr const char* kTimes = "stand-in.txt";
constexpr const char* kDone = "stand-in-done.txt";

/// $1 is the pause before each moment, and $2 how many moments are there already.
constexpr const char* kProgram = R"(
n=0
while read -r time; do
  n=$((n + 1)); [ "$n" -le "$2" ] && continue
  sleep "$1" || exit 3
  echo "$time" >> stand-in-done.txt || exit 4
  echo "stand-in reached $time"
done < stand-in.txt
)";

/// Only of whole lines, for the last one may be cut.
std::vector<double> numbers_in(const fs::path& file) {
    const auto text = files::read_all(file);
    if (!text) return {};
    std::istringstream stream(text.value().substr(0, text.value().rfind('\n') + 1));
    std::vector<double> numbers;
    for (double number = 0.0; stream >> number;) numbers.push_back(number);
    return numbers;
}

class StandInSolver : public Solver {
  public:
    [[nodiscard]] std::string name() const override { return "stand-in-solver"; }
    [[nodiscard]] std::string label() const override { return "The stand-in"; }
    [[nodiscard]] std::string how_to_get() const override { return "cmake --build --preset release"; }
    [[nodiscard]] Outcome<fs::path> program() const override { return fs::path(); }
    [[nodiscard]] SolverAbilities abilities() const override {
        return {.physics = {"structure"},
                .models = {"neo-Hookean"},
                .conditions = {"hold", "move"},
                .can_go_on = true};
    }

    [[nodiscard]] std::vector<validation::Mistake> check(const validation::Study& study,
                                                         const fs::path&) const override {
        for (const auto& [name, value] : study.raw.items()) {
            if (name == "pause" && value.is_number()) continue;
            return {{{"E-NOTFOUND", std::format("The stand-in has no setting {}", name), "Use pause"},
                     0,
                     "steps[1]." + study.raw_name,
                     true}};
        }
        return {};
    }
    [[nodiscard]] Outcome<std::vector<std::string>> write_input(const SolverStep& step,
                                                                const fs::path& folder) const override {
        std::string text;
        for (const double time : step.study.save.times(1.0 / step.study.steps, 1.0)) {
            text += std::format("{}\n", time);
        }
        std::error_code ignored;
        fs::remove(folder / kDone, ignored);
        const auto written = files::write_safely(folder / kTimes, text);
        if (!written) return written.problem();
        return std::vector<std::string>{kTimes};
    }
    [[nodiscard]] Outcome<double> start(const SolverStep& step, const fs::path& folder,
                                        const Limits& limits) const override {
        return run(step, folder, limits, 0);
    }
    [[nodiscard]] Outcome<double> go_on(const SolverStep& step, const fs::path& folder,
                                        const Limits& limits) const override {
        return run(step, folder, limits, numbers_in(folder / kDone).size());
    }
    [[nodiscard]] SolverProgress progress(std::string_view messages) const override {
        constexpr std::string_view mark = "stand-in reached ";
        const auto place = messages.rfind(mark);
        if (place == std::string_view::npos) return {};
        std::istringstream rest{std::string(messages.substr(place + mark.size()))};
        double time = 0.0;
        rest >> time;
        return {.share = time, .values = {{"time (s)", time}}};
    }
    [[nodiscard]] SolverResults saved_moments(const SolverStep& step, const fs::path& folder) const override {
        SolverResults results;
        for (const double time : numbers_in(folder / kDone)) {
            geometry::Field movement{field_names::kMovement, true, 3,
                                     std::vector<double>(3 * step.mesh.points.size())};
            for (const auto& one : step.study.conditions) {
                for (const auto point : step.regions.at(one.where)) {
                    for (std::size_t axis = 0; axis < 3; ++axis) {
                        movement.values[3 * static_cast<std::size_t>(point) + axis] = time * one.value[axis];
                    }
                }
            }
            results.moments.push_back(
                {time,
                 {std::move(movement),
                  {field_names::kReaction, true, 3, std::vector<double>(3 * step.mesh.points.size())},
                  {field_names::kStress, false, 6, std::vector<double>(6 * step.mesh.tets.size())},
                  {field_names::kVolumeRatio, false, 1, std::vector<double>(step.mesh.tets.size(), 1.0)}}});
        }
        return results;
    }
    [[nodiscard]] Outcome<SolverResults> read_results(const SolverStep& step,
                                                      const fs::path& folder) const override {
        auto results = saved_moments(step, folder);
        if (results.moments.size() == numbers_in(folder / kTimes).size() && !results.moments.empty()) {
            return results;
        }
        return Problem{"E-RESULT", std::format("{} is not complete", (folder / kDone).string()),
                       "Run it again"};
    }

  private:
    static Outcome<double> run(const SolverStep& step, const fs::path& folder, const Limits& limits,
                               std::size_t done) {
        const auto pause = step.study.raw.is_object() ? step.study.raw.value("pause", 0.0) : 0.0;
        const auto ended = engine::run_program(
            {"/bin/sh", "-c", kProgram, "stand-in", std::format("{}", pause), std::format("{}", done)},
            folder, folder / kMessages, engine::Seconds(limits.time_s), {}, limits.stop);
        if (!ended) return ended.problem();
        if (const int code = ended.value().exit_code; code != 0) {
            return Problem{code == 4 ? "E-DISK" : "E-TOOL",
                           std::format("The stand-in ended with code {}", code), "Run it again"};
        }
        return ended.value().seconds;
    }
};

const bool added = [] {
    add_solver(std::make_shared<const StandInSolver>());
    return true;
}();

}  // namespace
}  // namespace matrix::adapters
