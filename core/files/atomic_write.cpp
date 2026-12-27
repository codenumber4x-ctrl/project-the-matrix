#include "core/files/atomic_write.hpp"

#include <fcntl.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>
#include <format>
#include <fstream>
#include <iterator>

namespace matrix::files {
namespace {

Problem disk_problem(const std::filesystem::path& path) {
    return {"E-DISK", std::format("{} could not be written: {}", path.string(), std::strerror(errno)),
            "Free space, or choose another folder"};
}

bool write_and_flush(int file, std::string_view data) {
    while (!data.empty()) {
        const auto count = ::write(file, data.data(), data.size());
        if (count < 0 && errno == EINTR) continue;
        if (count < 0) return false;
        data.remove_prefix(static_cast<std::size_t>(count));
    }
    return ::fsync(file) == 0;
}

}  // namespace

Outcome<Written> write_safely(const std::filesystem::path& path, std::string_view data) {
    auto beside = path;
    beside += std::format(".{}.part", ::getpid());
    const int file = ::open(beside.c_str(), O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
    if (file < 0) return disk_problem(path);
    const bool written = write_and_flush(file, data);
    const int reason = errno;
    ::close(file);
    if (!written || ::rename(beside.c_str(), path.c_str()) != 0) {
        const auto problem = (errno = written ? errno : reason, disk_problem(path));
        ::unlink(beside.c_str());
        return problem;
    }
    return Written{};
}

Outcome<std::string> read_all(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file || std::filesystem::is_directory(path)) {
        return Problem{"E-READ", std::format("{} cannot be opened", path.string()),
                       "Check the name and the folder"};
    }
    return std::string(std::istreambuf_iterator<char>(file), {});
}

}  // namespace matrix::files
