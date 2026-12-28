#include "engine/study/keep.hpp"

#include <format>

#include "core/files/atomic_write.hpp"
#include "engine/study/answer.hpp"

namespace fs = std::filesystem;

namespace matrix::engine {
namespace {

std::string as_csv(const adapters::SolverTable& table) {
    std::string text;
    const auto add_row = [&](const auto& row, const auto& as_text) {
        for (std::size_t i = 0; i < row.size(); ++i) text += (i > 0 ? "," : "") + as_text(row[i]);
        text += "\n";
    };
    add_row(table.columns, [](const std::string& name) {
        return name.find(',') == std::string::npos ? name : "\"" + name + "\"";
    });
    for (const auto& row : table.rows) add_row(row, [](double value) { return std::format("{}", value); });
    return text;
}

std::string as_series(const std::vector<std::pair<double, std::string>>& files) {
    std::string text =
        "<?xml version=\"1.0\"?>\n<VTKFile type=\"Collection\" version=\"0.1\">\n<Collection>\n";
    for (const auto& [time_s, name] : files) {
        text += std::format("<DataSet timestep=\"{}\" file=\"{}\"/>\n", time_s, name);
    }
    return text + "</Collection>\n</VTKFile>\n";
}

}  // namespace

Outcome<std::vector<std::string>> keep_moments(const adapters::SolverResults& results,
                                               const geometry::Mesh& mesh,
                                               const std::vector<geometry::Point>& fibres,
                                               const fs::path& folder, bool reached_end) {
    if (results.cells) {  // write_vtu for them comes with the first solver that has some
        return Problem{"E-RESULT", "Results on cells with any number of faces cannot be kept yet",
                       "Use a solver with four-sided elements"};
    }
    std::vector<std::pair<double, std::string>> files;
    const auto count = results.moments.size();
    std::error_code failed;
    if (count > 1 || !reached_end) fs::create_directories(folder / kMoments, failed);
    if (!results.tables.empty()) fs::create_directories(folder / "tables", failed);
    for (std::size_t i = 0; i < count; ++i) {
        const auto& moment = results.moments[i];
        const auto name = reached_end && i + 1 == count ? std::string(kResult)
                                                        : std::format("{}/{:04}.vtu", kMoments, i + 1);
        const auto fields = with_our_own(moment.fields, fibres);
        const auto written = geometry::write_vtu(folder / name, results.mesh.value_or(mesh), fields);
        if (!written) return written.problem();
        files.emplace_back(moment.time_s, name);
    }
    std::vector<std::string> names;
    for (const auto& file : files) names.push_back(file.second);
    if (count > 1 || (count > 0 && !reached_end)) {
        const auto written = files::write_safely(folder / kSeries, as_series(files));
        if (!written) return written.problem();
        names.emplace_back(kSeries);
    }
    for (const auto& table : results.tables) {
        const auto name = std::format("tables/{}.csv", table.name);
        if (const auto written = files::write_safely(folder / name, as_csv(table)); !written) {
            return written.problem();
        }
        names.push_back(name);
    }
    return names;
}

}  // namespace matrix::engine
