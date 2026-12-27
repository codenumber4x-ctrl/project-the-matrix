#pragma once

#include <filesystem>

#include "core/errors/outcome.hpp"

namespace matrix::files {

/// A temporary folder that disappears with this object.
class ScratchFolder {
  public:
    /// E-DISK if the place for temporary files, $TMPDIR or /tmp, cannot be used.
    static Outcome<ScratchFolder> make();
    /// For tests: throws in place of E-DISK.
    ScratchFolder();
    ~ScratchFolder();
    ScratchFolder(ScratchFolder&& other) noexcept : path_(std::exchange(other.path_, {})) {}
    ScratchFolder& operator=(ScratchFolder&&) = delete;

    [[nodiscard]] const std::filesystem::path& path() const { return path_; }

  private:
    explicit ScratchFolder(std::filesystem::path path) : path_(std::move(path)) {}
    std::filesystem::path path_;
};

}  // namespace matrix::files
