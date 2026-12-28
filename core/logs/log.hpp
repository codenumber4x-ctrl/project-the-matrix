#pragma once

#include <filesystem>
#include <string>

#include "core/errors/outcome.hpp"

namespace matrix {

enum class LogLevel { fault, normal, detail };

/// One line with the time, in a file for each day. Never pass names or values of the user's work. A log that
/// cannot be written stops nothing.
void write_log(LogLevel level, const std::string& module, const std::string& text);

/// Removes logs that are too old, and then the oldest until the rest is small enough.
void clean_logs(int days, std::uintmax_t bytes);

/// One text file with all logs since that day (2026-12-27), for the user to read and to add to a report.
Outcome<std::filesystem::path> collect_logs(const std::string& since, const std::filesystem::path& target);

}  // namespace matrix
