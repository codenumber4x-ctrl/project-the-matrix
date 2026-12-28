#pragma once

#include <string>

namespace matrix::engine {

/// A whole study file with comments: water that flows through a plain box between still walls. It can be run
/// as it is, in some seconds. The numbers are examples, for the user to change.
std::string channel_text(const std::string& name, const std::string& solver);

}  // namespace matrix::engine
