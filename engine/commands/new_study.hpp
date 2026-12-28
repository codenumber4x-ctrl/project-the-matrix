#pragma once

#include <string>

#include "core/project/project.hpp"

namespace matrix::engine {

struct NewStudy {
    std::string name;
    Item part;
    std::string mesh;  ///< ID of a finished mesh, or empty
    bool is_muscle = false;
    std::string mesher;
    std::string solver;
    bool for_parts = false;  ///< a list of parts, without example values
};

/// A whole study file with comments: a bone that is held and loaded, or a muscle that contracts between two
/// held ends. It can be run as it is. The numbers are examples with their sources, for the user to change.
std::string text_of(const NewStudy& study);

/// True when a tag of the part says so.
bool is_muscle(const Item& part);

}  // namespace matrix::engine
