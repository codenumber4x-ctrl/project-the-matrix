#include "engine/jobs/solver_messages.hpp"

#include <algorithm>
#include <condition_variable>
#include <cstdlib>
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

std::optional<double> time_reached(const std::string& text) {
    constexpr std::string_view mark = "converged at time : ";
    const auto place = text.rfind(mark);
    if (place == std::string::npos) return std::nullopt;
    const char* number = text.c_str() + place + mark.size();
    char* end = nullptr;
    const double time = std::strtod(number, &end);
    return end == number ? std::nullopt : std::optional(time);
}

SolverMessages::SolverMessages(std::filesystem::path file, Tell tell)
    : file_(std::move(file)), tell_(std::move(tell)), thread_([this](const std::stop_token& done) {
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
    text = without_titles(std::move(text));
    if (const auto time = time_reached(text)) share_ = *time;
    const auto start = text.find_first_not_of('\n');
    if (start == std::string::npos) return;
    tell_("solve", std::min(share_, 1.0), text.substr(start, text.find_last_not_of('\n') + 1 - start));
}

}  // namespace matrix::engine
