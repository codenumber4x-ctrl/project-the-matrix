#pragma once

#include <cstdlib>
#include <filesystem>
#include <string>

namespace matrix::tests {

/// Points MATRIX_TOOLS at another folder while this object lives.
class ToolFolder {
  public:
    explicit ToolFolder(const std::filesystem::path& folder) {
        if (const char* old = std::getenv("MATRIX_TOOLS")) before_ = old;
        ::setenv("MATRIX_TOOLS", folder.c_str(), 1);
    }
    ~ToolFolder() {
        before_.empty() ? ::unsetenv("MATRIX_TOOLS") : ::setenv("MATRIX_TOOLS", before_.c_str(), 1);
    }
    ToolFolder(const ToolFolder&) = delete;
    ToolFolder& operator=(const ToolFolder&) = delete;

  private:
    std::string before_;
};

}  // namespace matrix::tests
