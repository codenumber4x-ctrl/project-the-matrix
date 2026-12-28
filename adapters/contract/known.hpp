#pragma once

#include <format>
#include <memory>
#include <string>
#include <vector>

#include "core/errors/outcome.hpp"

namespace matrix::adapters {

/// The tools that can do one job. The first one is the standard.
template <class Job>
using Known = std::vector<std::shared_ptr<const Job>>;

template <class Job>
Outcome<std::shared_ptr<const Job>> find_known(const Known<Job>& all, const std::string& name,
                                               const std::string& job) {
    std::string names;
    for (const auto& one : all) {
        if (name.empty() || one->name() == name) return one;
        names += (names.empty() ? "" : ", ") + one->name();
    }
    return Problem{"E-INPUT", std::format("There is no {} called {}", job, name),
                   names.empty() ? "Install The Matrix again" : "Use one of: " + names};
}

}  // namespace matrix::adapters
