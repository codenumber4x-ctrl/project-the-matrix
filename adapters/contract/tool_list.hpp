#pragma once

#include <format>
#include <memory>
#include <string>
#include <vector>

#include "core/errors/outcome.hpp"

namespace matrix::adapters {

/// The tools that can do one job, in the order in which they were added. The first is the standard.
template <class Tool>
class ToolList {
  public:
    explicit ToolList(std::string job) : job_(std::move(job)) {}

    /// A second one of the same name takes the place of the first.
    void add(std::shared_ptr<const Tool> tool) {
        for (auto& one : tools_) {
            if (one->name() == tool->name()) return one = std::move(tool), void();
        }
        tools_.push_back(std::move(tool));
    }
    [[nodiscard]] const std::vector<std::shared_ptr<const Tool>>& all() const { return tools_; }
    [[nodiscard]] Outcome<std::shared_ptr<const Tool>> find(const std::string& name) const {
        std::string names;
        for (const auto& one : tools_) {
            if (name.empty() || one->name() == name) return one;
            names += (names.empty() ? "" : ", ") + one->name();
        }
        return Problem{"E-NOTFOUND", std::format("There is no {} \"{}\"", job_, name),
                       names.empty() ? "Install one first" : "Use " + names};
    }

  private:
    std::string job_;
    std::vector<std::shared_ptr<const Tool>> tools_{};
};

}  // namespace matrix::adapters
