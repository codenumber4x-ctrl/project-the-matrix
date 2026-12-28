#pragma once

#include "adapters/contract/adapter.hpp"
#include "adapters/contract/mesher.hpp"

namespace matrix::ftetwild {

/// Its settings come from its own --help.
std::shared_ptr<const adapters::Adapter> make_adapter();
std::shared_ptr<const adapters::Mesher> make_mesher();

}  // namespace matrix::ftetwild
