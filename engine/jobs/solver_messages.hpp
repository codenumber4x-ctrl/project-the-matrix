#pragma once

#include <filesystem>
#include <mutex>
#include <thread>

#include "adapters/contract/solver.hpp"
#include "engine/study/mesh.hpp"

namespace matrix::engine {

/// Passes on what a solver writes into its file, and how far it is, as long as this object lives.
class SolverMessages {
  public:
    /// `solver` knows what its own messages say about how far it is.
    SolverMessages(std::filesystem::path file, Tell tell, std::shared_ptr<const adapters::Solver> solver);

    /// Everything that is new since the last time.
    void pass_on();

  private:
    void pass_on_piece(std::string text);

    std::filesystem::path file_;
    Tell tell_;
    std::shared_ptr<const adapters::Solver> solver_;
    std::mutex alone_;
    std::streamoff length_ = 0;
    double share_ = 0.0;
    std::jthread thread_;  // last, for it uses the rest
};

/// Without the titles that some programs give to their terminal.
std::string without_titles(std::string text);

}  // namespace matrix::engine
