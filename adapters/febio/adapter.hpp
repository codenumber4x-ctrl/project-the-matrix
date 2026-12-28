#pragma once

#include <memory>

#include "adapters/contract/adapter.hpp"

namespace matrix::febio {

/// FEBio, whose features come from FEBio itself: packaging/febio/list_features.cpp asks it.
std::shared_ptr<const adapters::Adapter> make_adapter();

}  // namespace matrix::febio
