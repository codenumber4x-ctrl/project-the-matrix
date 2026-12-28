#include "engine/jobs/solver_messages.hpp"

#include <algorithm>
#include <condition_variable>
#include <fstream>

namespace matrix::engine {
namespace {

constexpr std::size_t kAtOnce = 64 * 1024;  ///< bytes in one piece

}  // namespace

std::string without_titles(std::string text) {
    std::size_t start = 0;
    while ((start = text.find("\x1b]", start)) != std::string::npos) {
        const auto end = text.find('\x07', start);
        if (end == std::string::npos) break;
        text.erase(start, end + 1 - start);
    }
    return text;
}

SolverMessages::SolverMessages(std::filesystem::path file, Tell tell,
                               std::shared_ptr<const adapters::Solver> solver)
    : file_(std::move(file)),
      tell_(std::move(tell)),
      solver_(std::move(solver)),
      thread_([this](const std::stop_token& done) {
          std::mutex own;
          std::condition_variable_any end;
          std::unique_lock lock(own);
          const auto never = [] { return false; };
          while (!done.stop_requested()) {
              pass_on();
              end.wait_for(lock, done, std::chrono::milliseconds(300), never);
          }
      }) {}

void SolverMessages::pass_on() {
    const std::scoped_lock lock(alone_);
    std::ifstream file(file_, std::ios::binary);
    file.seekg(length_);
    std::string piece(kAtOnce, '\0');
    while (file.read(piece.data(), static_cast<std::streamsize>(kAtOnce)) || file.gcount() > 0) {
        length_ += file.gcount();
        pass_on_piece(piece.substr(0, static_cast<std::size_t>(file.gcount())));
    }
}

void SolverMessages::pass_on_piece(std::string text) {
    // Never back: a solver can name 0 % once more at its end, or a number is cut between two pieces
    if (const auto share = solver_->progress(text).share) share_ = std::max(share_, *share);
    text = without_titles(std::move(text));
    const auto start = text.find_first_not_of('\n');
    if (start == std::string::npos) return;
    tell_("solve", std::min(share_, 1.0), text.substr(start, text.find_last_not_of('\n') + 1 - start));
}

}  // namespace matrix::engine
