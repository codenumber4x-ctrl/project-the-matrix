#pragma once

#include <signal.h>

#include <cstdlib>
#include <fstream>

#include "core/files/atomic_write.hpp"
#include "core/files/scratch.hpp"
#include "core/links/engine_client.hpp"

namespace matrix::tests {

/// Gives a test its own engine, and ends it afterwards.
class EngineFolder {
  public:
    explicit EngineFolder(const char* idle_s = "60") {
        ::setenv("MATRIX_ENGINE_FOLDER", folder_.path().c_str(), 1);
        ::setenv("MATRIX_ENGINE_IDLE_S", idle_s, 1);
#ifdef MATRIX_PRELOAD  // the same as for the Python tests, see tests/CMakeLists.txt
        ::setenv("LD_PRELOAD", MATRIX_PRELOAD, 1);
        ::setenv("ASAN_OPTIONS", "detect_leaks=0", 1);
#endif
    }
    ~EngineFolder() {
        // The engine holds its lock until it is gone. Then its folder can be removed.
        if (const int process = process_of_engine(); process > 0) {
            ::kill(process, SIGTERM);
            for (int i = 0; i < 1000 && process_of_engine() > 0; ++i) ::usleep(20'000);
        }
        ::unsetenv("MATRIX_ENGINE_FOLDER");
        ::unsetenv("MATRIX_ENGINE_IDLE_S");
    }
    EngineFolder(const EngineFolder&) = delete;
    EngineFolder& operator=(const EngineFolder&) = delete;

    [[nodiscard]] const std::filesystem::path& path() const { return folder_.path(); }

    /// 0 when it does not run.
    [[nodiscard]] int process_of_engine() const {
        for (const auto& entry : std::filesystem::directory_iterator("/proc")) {
            const auto name = entry.path().filename().string();
            if (name.find_first_not_of("0123456789") != std::string::npos) continue;
            const auto words = files::read_all(entry.path() / "cmdline");
            if (words && words.value().find("matrix.engine.service") != std::string::npos &&
                words.value().find(path().string()) != std::string::npos) {
                return std::stoi(name);
            }
        }
        return 0;
    }

  private:
    files::ScratchFolder folder_;
};

}  // namespace matrix::tests
