#pragma once

#include <string>

#include "core/validation/flow.hpp"

namespace matrix::engine {

struct NewFlow {
    std::string name;
    std::string part;       ///< its ID
    std::string part_name;  ///< for a comment
    bool is_water = false;
    std::string solver;
    validation::Box box{};  ///< of the part
};

/// A whole study file with comments: air or water that flows past a part. It can be run as it is, in about a
/// minute. The numbers are examples with their sources, for the user to change.
std::string text_of(const NewFlow& flow);

}  // namespace matrix::engine
