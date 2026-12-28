#include <algorithm>
#include <charconv>
#include <cmath>
#include <format>
#include <string_view>

#include "adapters/febio/febio.hpp"
#include "core/files/atomic_write.hpp"

namespace matrix::febio {
namespace {

namespace fs = std::filesystem;

constexpr double end_time = 1.0;

/// The last block of numbers in one of FEBio's text logs.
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

/// `text` starts after its time mark.
Outcome<Table> parse_table(const fs::path& path, std::string_view text, std::size_t rows,
                           std::size_t columns) {
    Table table;
    auto line = next_line(text);
    if (!take_number(line, table.time)) return incomplete(path, "its time is not a number");
    table.values.reserve(rows * columns);
    std::size_t row = 0;
    while (!text.empty()) {
        line = next_line(text);
        if (line.empty() || line.front() == '*') continue;
        double number = 0.0;
        if (!take_number(line, number) || number != static_cast<double>(row + 1)) {
            return incomplete(path, std::format("line {} is missing", row + 1));
        }
        for (std::size_t i = 0; i < columns; ++i) {
            double value = 0.0;
            if (!take_number(line, value) || !std::isfinite(value)) {
                return incomplete(path, std::format("line {} is damaged", row + 1));
            }
            table.values.push_back(value);
        }
        ++row;
    }
    if (row != rows) return incomplete(path, std::format("it has {} lines, not {}", row, rows));
    return table;
}

Outcome<Table> read_table(const fs::path& path, std::size_t rows, std::size_t columns) {
    const auto file = files::read_all(path);
    if (!file) return incomplete(path, "it cannot be read");
    const std::string_view text = file.value();
    const auto start = text.rfind(time_mark);
    if (start == std::string_view::npos) return incomplete(path, "it holds no results");
    return parse_table(path, text.substr(start + time_mark.size()), rows, columns);
}

/// Every whole block of numbers. A stopped run may leave a last one that is cut.
std::vector<Table> read_tables(const fs::path& path, std::size_t rows, std::size_t columns) {
    std::vector<Table> tables;
    const auto file = files::read_all(path);
    std::string_view text = file ? std::string_view(file.value()) : std::string_view();
    for (auto start = text.find(time_mark); start != std::string_view::npos; start = text.find(time_mark)) {
        text.remove_prefix(start + time_mark.size());
        const auto end = text.find(time_mark);
        const auto block = text.substr(0, end);
        // Without its last line end, a number may have lost digits.
        auto table = parse_table(path, block, rows, columns);
        if (table && block.ends_with('\n')) tables.push_back(std::move(table.value()));
    }
    return tables;
}

/// FEBio does not say that the disk is full.
Problem or_full_disk(const fs::path& folder, const Problem& problem) {
    std::error_code error;
    if (const auto disk = fs::space(folder, error); error || disk.available >= 65536) return problem;
    return {"E-DISK", std::format("The disk of {} is full: {}", folder.string(), problem.text),
            "Free space and run it again, or choose another folder"};
}

/// The text inside FEBio's last box of asterisks that is headed ERROR, or else its last line.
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

/// The last time at which FEBio found an answer, and whether it began to solve at all.
struct Progress {
    bool started = false;
    double time = 0.0;
};

Progress progress_of(std::string_view log) {
    Progress progress;
    progress.started = log.find("beginning time step") != std::string_view::npos;
    constexpr std::string_view mark = "converged at time :";
    if (const auto at = log.rfind(mark); at != std::string_view::npos) {
        auto rest = log.substr(at + mark.size());
        take_number(rest, progress.time);
    }
    return progress;
}

}  // namespace

std::vector<Moment> saved_moments(const fs::path& folder, const geometry::Mesh& mesh) {
    const auto at_points = read_tables(folder / "points.txt", mesh.points.size(), 6);
    const auto at_elements = read_tables(folder / "elements.txt", mesh.tets.size(), 7);
    std::vector<Moment> moments;
    for (std::size_t n = 0; n < std::min(at_points.size(), at_elements.size()); ++n) {
        Moment moment{.time = at_points[n].time, .move_m = {}, .stress_Pa = {}};
        for (std::size_t i = 0; i < mesh.points.size(); ++i) {
            const double* row = &at_points[n].values[6 * i];
            moment.move_m.push_back({row[0], row[1], row[2]});
        }
        for (std::size_t i = 0; i < mesh.tets.size(); ++i) {
            std::copy_n(&at_elements[n].values[7 * i], 6, moment.stress_Pa.emplace_back().begin());
        }
        moments.push_back(std::move(moment));
    }
    return moments;
}

Outcome<Results> solve(const Model& model, const fs::path& folder, engine::Seconds limit, int threads) {
    if (threads < 1) return Problem{"E-INPUT", std::format("Threads is {}", threads), "Give 1 or more"};
    if (auto problem = check_room(
            static_cast<double>(model.mesh.points.size()),
            static_cast<double>(model.mesh.tets.size()) * (model.save_steps ? model.steps : 1), folder)) {
        return *problem;
    }
    const auto input = write_feb(model);
    if (!input) return input.problem();
    const auto program = engine::find_tool("febio", "febio4");
    if (!program) return program.problem();

    // Results of an earlier run must never be taken for this one.
    for (const char* name : {"points.txt", "elements.txt", "model.log", "messages.txt"}) {
        std::error_code ignored;
        fs::remove(folder / name, ignored);
        if (fs::exists(folder / name, ignored)) {
            return Problem{"E-DISK", std::format("{} cannot be replaced", (folder / name).string()),
                           "Choose another folder"};
        }
    }
    if (const auto written = files::write_safely(folder / "model.feb", input.value()); !written) {
        return written.problem();
    }
    // -noconfig: a settings file beside the program could choose another linear solver or load plugins.
    const auto run = engine::run_program(
        {program.value().string(), "-i", "model.feb", "-o", "model.log", "-nosplash", "-noconfig"}, folder,
        folder / "messages.txt", limit,
        {std::format("OMP_NUM_THREADS={}", threads), std::format("MKL_NUM_THREADS={}", threads),
         "OMP_WAIT_POLICY=passive"});
    if (!run) return run.problem();

    if (run.value().exit_code != 0) {
        const auto messages = files::read_all(folder / "messages.txt");
        const std::string log = messages ? messages.value() : std::string();
        const auto progress = progress_of(log);
        if (run.value().exit_code < 128 && progress.started) {
            return Problem{"E-CONVERGE",
                           std::format("FEBio stopped at {:.0f} % of the run: {}", 100.0 * progress.time,
                                       message_of(log)),
                           progress.time > 0.0
                               ? "Use more steps, or a smaller load"
                               : std::format("Look at the holds and the size of the load, then read {}",
                                             (folder / "messages.txt").string())};
        }
        return or_full_disk(
            folder,
            {"E-TOOL", std::format("FEBio ended with code {}: {}", run.value().exit_code, message_of(log)),
             std::format("Read {}", (folder / "messages.txt").string())});
    }

    const std::size_t points = model.mesh.points.size();
    const std::size_t elements = model.mesh.tets.size();
    const auto at_points = read_table(folder / "points.txt", points, 6);
    const auto at_elements = read_table(folder / "elements.txt", elements, 7);
    if (!at_points || !at_elements) {
        const auto problem = or_full_disk(folder, at_points ? at_elements.problem() : at_points.problem());
        std::error_code ignored;  // tables that end anywhere must not be taken for a result
        for (const char* name : {"points.txt", "elements.txt"}) fs::remove(folder / name, ignored);
        return problem;
    }
    if (const double time = std::min(at_points.value().time, at_elements.value().time);
        std::abs(time - end_time) > 1e-6) {
        return Problem{"E-CONVERGE", std::format("FEBio stopped at {:.0f} % of the run", 100.0 * time),
                       "Use more steps, or a smaller load"};
    }

    Results results;
    results.seconds = run.value().seconds;
    results.rounding_N = rounding_N(model);
    results.move_m.resize(points);
    results.reaction_N.resize(points);
    for (std::size_t i = 0; i < points; ++i) {
        for (std::size_t axis = 0; axis < 3; ++axis)
            results.move_m[i][axis] = at_points.value().values[6 * i + axis];
    }
    // FEBio writes the force of the solid on its holder, which is the opposite of the reaction. It leaves out
    // a load placed on a held point, and at free points it writes the inner force, which is not a reaction.
    std::vector<bool> held(points, false);
    for (const auto& move : model.moves) {
        for (const auto point : move.points) {
            const auto i = static_cast<std::size_t>(point);
            held[i] = true;
            for (std::size_t axis = 0; axis < 3; ++axis) {
                results.reaction_N[i][axis] = -at_points.value().values[6 * i + 3 + axis];
            }
        }
    }
    for (const auto& load : model.loads) {
        const Point each = (1.0 / static_cast<double>(load.points.size())) * load.force_N;
        for (const auto point : load.points) {
            const auto i = static_cast<std::size_t>(point);
            if (held[i]) results.reaction_N[i] = results.reaction_N[i] - each;
        }
    }
    results.stress_Pa.resize(elements);
    results.volume_ratio.resize(elements);
    for (std::size_t i = 0; i < elements; ++i) {
        for (std::size_t j = 0; j < 6; ++j) results.stress_Pa[i][j] = at_elements.value().values[7 * i + j];
        results.volume_ratio[i] = at_elements.value().values[7 * i + 6];
    }
    return results;
}

}  // namespace matrix::febio
