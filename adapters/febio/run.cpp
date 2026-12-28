#include <algorithm>
#include <charconv>
#include <cmath>
#include <format>
#include <string_view>

#include "adapters/febio/adapter.hpp"
#include "adapters/febio/febio.hpp"
#include "core/files/atomic_write.hpp"

namespace matrix::febio {
namespace {

namespace fs = std::filesystem;

/// The numbers of one time in one of FEBio's text logs.
struct Table {
    double time = 0.0;
    std::vector<double> values;  ///< row after row
};

std::string_view next_line(std::string_view& text) {
    const auto end = text.find('\n');
    const auto line = text.substr(0, end);
    text.remove_prefix(end == std::string_view::npos ? text.size() : end + 1);
    return line;
}

/// Reads one number and moves past it and one comma.
bool take_number(std::string_view& line, double& value) {
    while (!line.empty() && line.front() == ' ') line.remove_prefix(1);
    const auto [end, error] = std::from_chars(line.data(), line.data() + line.size(), value);
    if (error != std::errc{}) return false;
    line.remove_prefix(static_cast<std::size_t>(end - line.data()));
    if (!line.empty() && line.front() == ',') line.remove_prefix(1);
    return true;
}

Problem incomplete(const fs::path& path, std::string_view why) {
    return {"E-RESULT", std::format("{} is not complete: {}", path.string(), why), "Run it again"};
}

constexpr std::string_view time_mark = "*Time  =";

Outcome<std::vector<Table>> tables_in(const fs::path& path, std::string_view text, std::size_t rows,
                                      std::size_t columns) {
    std::vector<Table> tables;
    const auto is_whole = [&] { return tables.empty() || tables.back().values.size() == rows * columns; };
    const auto too_short = [&] {
        return incomplete(
            path, std::format("it has {} lines, not {}", tables.back().values.size() / columns, rows));
    };
    while (!text.empty()) {
        auto line = next_line(text);
        if (line.starts_with(time_mark)) {
            if (!is_whole()) return too_short();
            line.remove_prefix(time_mark.size());
            auto& table = tables.emplace_back();
            if (!take_number(line, table.time)) return incomplete(path, "its time is not a number");
            table.values.reserve(rows * columns);
            continue;
        }
        if (tables.empty() || line.empty() || line.front() == '*') continue;
        auto& values = tables.back().values;
        const auto row = values.size() / columns + 1;
        double number = 0.0;
        if (!take_number(line, number) || number != static_cast<double>(row)) {
            return incomplete(path, std::format("line {} is missing", row));
        }
        for (std::size_t i = 0; i < columns; ++i) {
            double value = 0.0;
            if (!take_number(line, value) || !std::isfinite(value)) {
                return incomplete(path, std::format("line {} is damaged", row));
            }
            values.push_back(value);
        }
    }
    if (tables.empty()) return incomplete(path, "it holds no results");
    if (!is_whole()) return too_short();
    return tables;
}

Outcome<std::vector<Table>> read_tables(const fs::path& path, std::size_t rows, std::size_t columns) {
    const auto file = files::read_all(path);
    if (!file) return incomplete(path, "it cannot be read");
    return tables_in(path, file.value(), rows, columns);
}

/// A run that was stopped, or is still at work, may leave a last table that is cut. Without its last line
/// end, a number may have lost digits.
std::vector<Table> read_whole_tables(const fs::path& path, std::size_t rows, std::size_t columns) {
    const auto file = files::read_all(path);
    std::string_view text = file ? std::string_view(file.value()) : std::string_view();
    auto tables = tables_in(path, text, rows, columns);
    if (!tables || !text.ends_with('\n')) {
        const auto last = text.rfind(time_mark);
        tables = tables_in(path, text.substr(0, last == std::string_view::npos ? 0 : last), rows, columns);
    }
    return tables ? std::move(tables.value()) : std::vector<Table>();
}

/// FEBio does not say that the disk is full.
Problem or_full_disk(const fs::path& folder, const Problem& problem) {
    std::error_code error;
    if (const auto disk = fs::space(folder, error); error || disk.available >= 65536) return problem;
    return {"E-DISK", std::format("The disk of {} is full: {}", folder.string(), problem.text),
            "Free space and run it again, or choose another folder"};
}

/// The value of a curve as FEBio finds it.
double share_at(const Curve& curve, double time, double seconds) {
    if (curve.empty()) return time / seconds;
    const auto after = std::ranges::find_if(curve, [&](const auto& pair) { return pair[0] >= time; });
    if (after == curve.begin()) return curve.front()[1];
    if (after == curve.end()) return curve.back()[1];
    const auto& [t0, share0] = *(after - 1);
    const auto& [t1, share1] = *after;
    return share0 + (share1 - share0) * (time - t0) / (t1 - t0);
}

/// The last time at which FEBio found an answer, and whether it began to solve at all.
struct Progress {
    bool started = false;
    double time = 0.0;
};

Progress progress_of(std::string_view log) {
    Progress progress;
    progress.started = log.find("beginning time step") != std::string_view::npos;
    progress.time = share_reached(log).value_or(0.0);
    return progress;
}

}  // namespace

std::string message_of(std::string_view log) {
    std::string message, last;
    bool inside = false;
    while (!log.empty()) {
        auto line = next_line(log);
        const auto from = line.find_first_not_of(" *\t\r");
        if (from == std::string_view::npos) {
            if (inside && line.find("***") != std::string_view::npos && !message.empty()) inside = false;
            continue;
        }
        line = line.substr(from, line.find_last_not_of(" *\t\r") - from + 1);
        last = line;
        if (line == "ERROR") {
            inside = true;
            message.clear();
        } else if (inside) {
            message += (message.empty() ? "" : " ") + std::string(line);
        }
    }
    return message.empty() ? last : message;
}

namespace {

constexpr std::size_t point_columns = 6, element_columns = 8;

Results results_at(const Model& model, const Table& at_points, const Table& at_elements) {
    const std::size_t points = model.mesh.points.size(), elements = model.mesh.tets.size();
    Results results;
    results.time_s = at_points.time;
    results.move_m.resize(points);
    results.reaction_N.resize(points);
    for (std::size_t i = 0; i < points; ++i) {
        for (std::size_t axis = 0; axis < 3; ++axis) {
            results.move_m[i][axis] = at_points.values[point_columns * i + axis];
        }
    }
    // FEBio writes the force of the solid on its holder, which is the opposite of the reaction. It leaves out
    // a load placed on a held point, and at free points it writes the inner force, which is not a reaction.
    std::vector<bool> held(points, false);
    for (const auto& move : model.moves) {
        for (const auto point : move.points) {
            const auto i = static_cast<std::size_t>(point);
            held[i] = true;
            for (std::size_t axis = 0; axis < 3; ++axis) {
                results.reaction_N[i][axis] = -at_points.values[point_columns * i + 3 + axis];
            }
        }
    }
    const double share = share_at(model.movement_curve, results.time_s, model.seconds);
    for (const auto& load : model.loads) {
        const Point each = (share / static_cast<double>(load.points.size())) * load.force_N;
        for (const auto point : load.points) {
            const auto i = static_cast<std::size_t>(point);
            if (held[i]) results.reaction_N[i] = results.reaction_N[i] - each;
        }
    }
    results.stress_Pa.resize(elements);
    results.volume_ratio.resize(elements);
    results.volume_m3.resize(elements);
    for (std::size_t i = 0; i < elements; ++i) {
        const double* row = &at_elements.values[element_columns * i];
        std::copy_n(row, 6, results.stress_Pa[i].begin());
        results.volume_ratio[i] = row[6];
        results.volume_m3[i] = row[7];
    }
    return results;
}

constexpr const char* kPoints = "points.txt";
constexpr const char* kElements = "elements.txt";
constexpr const char* kMessages = "messages.txt";
constexpr const char* kGoOnFile = "model.dmp";

/// Points that FEBio wrote after its last point to go on from are written again when it goes on, and the last
/// table may be cut. Only whole tables stay.
std::optional<Problem> keep_whole_tables(const fs::path& path) {
    const auto file = files::read_all(path);
    if (!file) return incomplete(path, "it cannot be read");
    const auto& text = file.value();
    const auto last = text.rfind(time_mark);
    if (text.ends_with('\n') || last == std::string::npos) return std::nullopt;
    const auto written = files::write_safely(path, text.substr(0, last));
    return written ? std::nullopt : std::optional(written.problem());
}

/// A time that is there twice was calculated again after going on. The later one counts.
void drop_repeated(std::vector<Table>& tables) {
    std::vector<Table> kept;
    for (auto& table : tables) {
        while (!kept.empty() && kept.back().time >= table.time) kept.pop_back();
        kept.push_back(std::move(table));
    }
    tables = std::move(kept);
}

Problem why_it_ended(int exit_code, const Model& model, const fs::path& folder) {
    const auto messages = files::read_all(folder / kMessages);
    const std::string log = messages ? messages.value() : std::string();
    const auto progress = progress_of(log);
    const auto place = (folder / kMessages).string();
    if (exit_code < 128 && progress.started) {
        return {"E-CONVERGE",
                std::format("FEBio stopped at {:.0f} % of the run: {}", 100.0 * progress.time / model.seconds,
                            message_of(log)),
                progress.time > 0.0
                    ? "Use more steps, or a smaller load"
                    : std::format("Look at the holds and the size of the load, then read {}", place)};
    }
    return or_full_disk(folder,
                        {"E-TOOL", std::format("FEBio ended with code {}: {}", exit_code, message_of(log)),
                         std::format("Read {}", place)});
}

Outcome<std::vector<Results>> run(const Model& model, const fs::path& folder, engine::Seconds limit,
                                  int threads, bool every_step) {
    if (threads < 1) return Problem{"E-INPUT", std::format("Threads is {}", threads), "Give 1 or more"};
    if (const auto problem = write_model(model, folder, every_step)) return *problem;
    const auto seconds = run_model(model, folder, {limit.count(), threads}, false);
    if (!seconds) return seconds.problem();
    auto results = read_moments(model, folder);
    if (results) {
        for (auto& one : results.value()) one.seconds = seconds.value();
    }
    return results;
}

}  // namespace

std::optional<double> share_reached(std::string_view messages) {
    constexpr std::string_view mark = "converged at time :";
    const auto place = messages.rfind(mark);
    if (place == std::string_view::npos) return std::nullopt;
    auto rest = messages.substr(place + mark.size());
    double time = 0.0;
    return take_number(rest, time) ? std::optional(time) : std::nullopt;
}

std::optional<Problem> write_model(const Model& model, const fs::path& folder, bool every_step) {
    const auto moments = every_step ? static_cast<std::size_t>(std::max(1, model.steps))
                                    : std::max<std::size_t>(1, model.save_at_s.size());
    if (auto problem = check_room(static_cast<double>(model.mesh.points.size()),
                                  static_cast<double>(model.mesh.tets.size() * moments), folder)) {
        return problem;
    }
    const auto input = write_feb(model, every_step);
    if (!input) return input.problem();
    // Results of an earlier run must never be taken for this one.
    for (const char* name : {kPoints, kElements, "model.log", kMessages, kGoOnFile}) {
        std::error_code ignored;
        fs::remove(folder / name, ignored);
        if (fs::exists(folder / name, ignored)) {
            return Problem{"E-DISK", std::format("{} cannot be replaced", (folder / name).string()),
                           "Choose another folder"};
        }
    }
    const auto written = files::write_safely(folder / kModelFile, input.value());
    return written ? std::nullopt : std::optional(written.problem());
}

Outcome<double> run_model(const Model& model, const fs::path& folder, const adapters::Limits& limits,
                          bool go_on) {
    const auto program = make_adapter()->program();
    if (!program) return program.problem();
    if (go_on) {
        if (!fs::exists(folder / kGoOnFile)) {
            return Problem{"E-CHECKPOINT", std::format("{} holds no moment to go on from", folder.string()),
                           "Run it again. To be able to go on, write save: under the step"};
        }
        for (const char* name : {kPoints, kElements}) {
            if (auto problem = keep_whole_tables(folder / name)) return *problem;
        }
    }
    // -noconfig: a settings file beside the program could choose another linear solver or load plugins.
    std::vector<std::string> command{program.value().string(),
                                     go_on ? "-r" : "-i",
                                     go_on ? kGoOnFile : kModelFile,
                                     "-o",
                                     "model.log",
                                     "-nosplash",
                                     "-noconfig"};
    if (!model.save_at_s.empty()) command.emplace_back("-dump=3");  // at each time to save
    const auto done =
        engine::run_program(command, folder, folder / kMessages, engine::Seconds(limits.time_s),
                            {std::format("OMP_NUM_THREADS={}", limits.cores),
                             std::format("MKL_NUM_THREADS={}", limits.cores), "OMP_WAIT_POLICY=passive"},
                            limits.stop);
    if (!done) return done.problem();
    if (done.value().exit_code != 0) {
        const auto problem = why_it_ended(done.value().exit_code, model, folder);
        // Stopped while it wrote the file to go on from
        if (go_on && problem.code == "E-TOOL") {
            return Problem{"E-CHECKPOINT", "The saved point cannot be used. " + problem.text, "Run it again"};
        }
        return problem;
    }
    return done.value().seconds;
}

Outcome<std::vector<Results>> read_moments(const Model& model, const fs::path& folder) {
    auto at_points = read_tables(folder / kPoints, model.mesh.points.size(), point_columns);
    auto at_elements = read_tables(folder / kElements, model.mesh.tets.size(), element_columns);
    if (!at_points || !at_elements) {
        const auto problem = or_full_disk(folder, at_points ? at_elements.problem() : at_points.problem());
        std::error_code ignored;  // tables that end anywhere must not be taken for a result
        for (const char* name : {kPoints, kElements}) fs::remove(folder / name, ignored);
        return problem;
    }
    drop_repeated(at_points.value());
    drop_repeated(at_elements.value());
    const std::size_t times = at_points.value().size();
    if (at_elements.value().size() != times) {
        return incomplete(folder / kElements, "it has other times than points.txt");
    }
    if (const double time = std::min(at_points.value().back().time, at_elements.value().back().time);
        std::abs(time / model.seconds - 1.0) > 1e-6) {
        return Problem{"E-CONVERGE",
                       std::format("FEBio stopped at {:.0f} % of the run", 100.0 * time / model.seconds),
                       "Use more steps, or a smaller load"};
    }
    std::vector<Results> results;
    for (std::size_t i = 0; i < times; ++i) {
        results.push_back(results_at(model, at_points.value()[i], at_elements.value()[i]));
        results.back().rounding_N = rounding_N(model);
    }
    return results;
}

Outcome<Results> solve(const Model& model, const fs::path& folder, engine::Seconds limit, int threads) {
    auto results = run(model, folder, limit, threads, false);
    if (!results) return results.problem();
    return std::move(results.value().back());
}

std::vector<Results> saved_moments(const Model& model, const fs::path& folder) {
    auto at_points = read_whole_tables(folder / kPoints, model.mesh.points.size(), point_columns);
    auto at_elements = read_whole_tables(folder / kElements, model.mesh.tets.size(), element_columns);
    drop_repeated(at_points);
    drop_repeated(at_elements);
    std::vector<Results> moments;
    for (std::size_t i = 0; i < std::min(at_points.size(), at_elements.size()); ++i) {
        moments.push_back(results_at(model, at_points[i], at_elements[i]));
    }
    return moments;
}

Outcome<std::vector<Results>> solve_over_time(const Model& model, const fs::path& folder,
                                              engine::Seconds limit, int threads) {
    return run(model, folder, limit, threads, true);
}

}  // namespace matrix::febio
