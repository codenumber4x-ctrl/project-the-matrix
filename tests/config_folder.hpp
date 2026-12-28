#pragma once

#include <cstdlib>
#include <string>

#include "core/files/scratch.hpp"

namespace matrix::tests {

/// Settings, logs, and recent projects of the user, in an empty folder while this object lives.
class ConfigFolder {
  public:
    ConfigFolder() {
        ::setenv("XDG_CONFIG_HOME", (folder_.path() / "config").c_str(), 1);
        ::setenv("XDG_STATE_HOME", (folder_.path() / "state").c_str(), 1);
    }
    ~ConfigFolder() {
        ::unsetenv("XDG_CONFIG_HOME");
        ::unsetenv("XDG_STATE_HOME");
    }
    ConfigFolder(const ConfigFolder&) = delete;
    ConfigFolder& operator=(const ConfigFolder&) = delete;

    [[nodiscard]] const std::filesystem::path& path() const { return folder_.path(); }

  private:
    files::ScratchFolder folder_;
};

}  // namespace matrix::tests
