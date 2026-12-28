#include "core/files/lock.hpp"

#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>

#include <array>
#include <cerrno>
#include <cstring>
#include <format>
#include <utility>

namespace matrix::files {

Outcome<Lock> Lock::take(const std::filesystem::path& path, const std::string& owner) {
    while (true) {
        const int file = ::open(path.c_str(), O_RDWR | O_CREAT | O_CLOEXEC, 0644);
        if (file < 0) {
            return Problem{"E-DISK",
                           std::format("{} could not be written: {}", path.string(), std::strerror(errno)),
                           "Choose a folder in which you may write"};
        }
        std::array<char, 200> text{};
        const auto length = ::read(file, text.data(), text.size());
        const std::string before(text.data(), length > 0 ? static_cast<std::size_t>(length) : 0);
        if (::flock(file, LOCK_EX | LOCK_NB) != 0) {
            ::close(file);
            return Problem{"E-LOCKED",
                           std::format("{} is open in {}", path.parent_path().string(),
                                       before.empty() ? "another program" : before),
                           "Close it there, or open a copy"};
        }
        // The other program may have removed the file between our two steps. Then this lock guards nothing.
        struct stat ours{}, there{};
        if (::fstat(file, &ours) != 0 || ::stat(path.c_str(), &there) != 0 || ours.st_ino != there.st_ino) {
            ::close(file);
            continue;
        }
        std::array<char, 200> computer{};
        ::gethostname(computer.data(), computer.size() - 1);
        const auto now = std::format("{} (process {} on {})", owner, ::getpid(), computer.data());
        const bool written = ::ftruncate(file, 0) == 0 && ::pwrite(file, now.data(), now.size(), 0) > 0;
        if (!written) {
            const Problem problem{
                "E-DISK", std::format("{} could not be written: {}", path.string(), std::strerror(errno)),
                "Free space, or choose another folder"};
            ::unlink(path.c_str());
            ::close(file);
            return problem;
        }
        return Lock(path, file, !before.empty());
    }
}

Lock::Lock(Lock&& other) noexcept
    : path_(std::move(other.path_)),
      file_(std::exchange(other.file_, -1)),
      left_behind_(other.left_behind_) {}

Lock::~Lock() {
    if (file_ < 0) return;
    ::unlink(path_.c_str());
    ::close(file_);
}

}  // namespace matrix::files
