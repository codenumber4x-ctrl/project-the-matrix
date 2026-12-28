#pragma once

#include <optional>
#include <string>

#include "core/links/engine_client.hpp"

/// How the engine and its workers talk: one JSON object on each line, through two pipes.
///
/// The engine sends the order, and later {"go": true}. A worker answers with one or more of
///   {"found": [mistakes]}, {"error": problem, "mistakes": [...]}, {"ready": {study, folder}},
///   {"progress": {step, share, text}}, and {"done": true}.
namespace matrix::engine {

struct Order {
    std::string task;  ///< check, run, or go on
    links::StudyOrder study;
};

Json as_json(const Order& order);
Order order_from_json(const Json& line);

Json as_json(const Problem& problem);
Problem problem_from_json(const Json& problem);
Json as_json(const std::vector<validation::Mistake>& mistakes);
std::vector<validation::Mistake> mistakes_from_json(const Json& mistakes);

/// The same names as in progress.jsonl.
Json as_json(const links::RunProgress& progress);

/// False when nobody reads any more.
bool send_line(int file, const Json& line);

/// Cuts what comes out of a pipe into lines.
class LineReader {
  public:
    explicit LineReader(int file) : file_(file) {}
    /// Reads once, which may wait. False at the end of the pipe.
    bool read_more();
    /// Nothing as long as no whole line is there.
    std::optional<Json> next();

  private:
    int file_;
    std::string text_;
};

}  // namespace matrix::engine
