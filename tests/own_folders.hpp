#pragma once

#include <cstdlib>

#include "core/files/scratch.hpp"

namespace matrix::tests {

/// Settings and kept lists of the user go to a new folder while this object lives, so that a test never
/// changes those of the person who runs it.
class OwnFolders {
  public:
    OwnFolders() {
        ::setenv("XDG_CONFIG_HOME", (folder_.path() / "config").c_str(), 1);
        ::setenv("XDG_CACHE_HOME", (folder_.path() / "cache").c_str(), 1);
    }
    ~OwnFolders() {
        ::unsetenv("XDG_CONFIG_HOME");
        ::unsetenv("XDG_CACHE_HOME");
    }
    OwnFolders(const OwnFolders&) = delete;
    OwnFolders& operator=(const OwnFolders&) = delete;

    [[nodiscard]] const std::filesystem::path& path() const { return folder_.path(); }

  private:
    files::ScratchFolder folder_;
};

}  // namespace matrix::tests
