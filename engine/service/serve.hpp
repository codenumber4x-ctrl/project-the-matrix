#pragma once

#include <filesystem>

namespace matrix::engine {

/// Listens on a socket that only this user can open. Ends when nobody needed it for $MATRIX_ENGINE_IDLE_S
/// seconds, else 10 minutes, or when asked to. Gives the exit code.
int serve(const std::filesystem::path& address);

}  // namespace matrix::engine
