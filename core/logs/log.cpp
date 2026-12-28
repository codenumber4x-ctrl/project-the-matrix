#include "core/logs/log.hpp"

#include <algorithm>
#include <chrono>
#include <format>
#include <fstream>
#include <mutex>
#include <string_view>
#include <vector>

#include "core/files/atomic_write.hpp"
#include "core/settings/settings.hpp"

namespace matrix {
namespace {

namespace fs = std::filesystem;

fs::path log_folder() { return settings::state_folder() / "logs"; }

std::string day(std::chrono::system_clock::time_point time) {
    return std::format("{:%F}", std::chrono::floor<std::chrono::days>(time));
}

/// The day is the name, so the order of the names is the order in time.
std::vector<fs::path> log_files() {
    std::vector<fs::path> files;
    std::error_code failed;
    for (const auto& entry : fs::directory_iterator(log_folder(), failed)) {
        if (entry.path().extension() == ".log") files.push_back(entry.path());
    }
    std::ranges::sort(files);
    return files;
}

}  // namespace

void write_log(LogLevel level, const std::string& module, const std::string& text) {
    static std::mutex one_at_a_time;
    const std::lock_guard guard(one_at_a_time);
    const auto detail = settings::value_of("logs.detail").get<std::string>();
    const auto most = detail == "faults"       ? LogLevel::fault
                      : detail == "everything" ? LogLevel::detail
                                               : LogLevel::normal;
    if (level > most) return;
    std::error_code failed;
    fs::create_directories(log_folder(), failed);
    const auto now = std::chrono::system_clock::now();
    const auto path = log_folder() / (day(now) + ".log");
    const bool new_day = !fs::exists(path, failed);
    std::string line = text;
    std::ranges::replace(line, '\n', ' ');
    std::ofstream(path, std::ios::app)
        << std::format("{:%FT%TZ} {} {}: {}\n", std::chrono::floor<std::chrono::milliseconds>(now),
                       level == LogLevel::fault ? "FAULT" : "info", module, line);
    if (new_day) {
        const auto megabytes = std::max(0.0, settings::value_of("logs.size").get<double>());
        clean_logs(static_cast<int>(settings::value_of("logs.keep").get<double>()),
                   static_cast<std::uintmax_t>(megabytes * 1e6));
    }
}

void clean_logs(int days, std::uintmax_t bytes) {
    const auto oldest = day(std::chrono::system_clock::now() - std::chrono::days(days));
    auto files = log_files();
    std::ranges::reverse(files);
    std::uintmax_t size = 0;
    std::error_code failed;
    for (const auto& file : files) {
        const auto own = fs::file_size(file, failed);
        size += failed ? 0 : own;
        if (file.stem().string() < oldest || size > bytes) fs::remove(file, failed);
    }
}

Outcome<fs::path> collect_logs(const std::string& since, const fs::path& target) {
    std::string all;
    for (const auto& file : log_files()) {
        if (file.stem().string() < since) continue;
        const auto text = files::read_all(file);
        if (text) all += text.value();
    }
    if (const auto written = files::write_safely(target, all); !written) return written.problem();
    return target;
}

}  // namespace matrix
