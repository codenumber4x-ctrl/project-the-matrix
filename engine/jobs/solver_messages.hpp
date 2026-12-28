#pragma once

#include <filesystem>
#include <mutex>
#include <thread>

#include "engine/study/mesh.hpp"

namespace matrix::engine {

/// Passes on what a solver writes into its file, and how far it is, as long as this object lives.
class SolverMessages {
  public:
    SolverMessages(std::filesystem::path file, Tell tell);

    /// Everything that is new since the last time.
    void pass_on();

  private:
    void pass_on_piece(std::string text);

    std::filesystem::path file_;
    Tell tell_;
    std::mutex alone_;
    std::streamoff length_ = 0;
    double share_ = 0.0;
    std::jthread thread_;  // last, for it uses the rest
};

/// Without the titles that some programs give to their terminal.
std::string without_titles(std::string text);

/// The last time that FEBio says it has reached, from 0 to 1.
std::optional<double> time_reached(const std::string& text);

}  // namespace matrix::engine
