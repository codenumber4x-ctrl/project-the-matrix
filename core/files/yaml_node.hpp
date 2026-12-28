#pragma once

#include <yaml-cpp/yaml.h>

#include "core/files/yaml.hpp"

namespace matrix::yaml {

/// The same as read, for a part of a file that is read already.
Outcome<Json> data_of(const YAML::Node& node, const std::string& name);

}  // namespace matrix::yaml
