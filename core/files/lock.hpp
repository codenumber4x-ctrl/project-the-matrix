#pragma once

#include <filesystem>
#include <optional>
#include <string>

#include "core/errors/outcome.hpp"

namespace matrix::files {

/// Stops two programs from changing one project. The computer frees it when a program dies, so a lock that
/// was left behind is taken over.
class Lock {
  public:
    /// `owner` is shown to the other program, for example "the window". E-LOCKED if someone else has it.
    static Outcome<Lock> take(const std::filesystem::path& file, const std::string& owner);
    Lock(Lock&& other) noexcept;
    Lock& operator=(Lock&&) = delete;
    ~Lock();

    /// The earlier owner ended without closing the project.
    [[nodiscard]] bool was_left_behind() const { return left_behind_; }

  private:
    Lock(std::filesystem::path path, int file, bool left_behind)
        : path_(std::move(path)), file_(file), left_behind_(left_behind) {}
    std::filesystem::path path_;
    int file_ = -1;
    bool left_behind_ = false;
};

}  // namespace matrix::files
