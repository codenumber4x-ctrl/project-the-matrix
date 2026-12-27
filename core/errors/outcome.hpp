#pragma once

#include <string>
#include <utility>
#include <variant>

namespace matrix {

/// Something the user can fix. Codes are listed in docs/modules/source/errors.yaml.
struct Problem {
    std::string code;  ///< for example E-UNIT
    std::string text;  ///< what is wrong
    std::string fix;   ///< what to do next
};

/// A value, or the problem that prevented it. Used in place of exceptions for user errors.
template <class T>
class [[nodiscard]] Outcome {
  public:
    Outcome(T value) : content_(std::move(value)) {}
    Outcome(Problem problem) : content_(std::move(problem)) {}

    [[nodiscard]] bool ok() const { return std::holds_alternative<T>(content_); }
    explicit operator bool() const { return ok(); }

    /// Only when ok(). Asking otherwise is a mistake in our code, so it throws.
    [[nodiscard]] const T& value() const { return std::get<T>(content_); }
    [[nodiscard]] T& value() { return std::get<T>(content_); }
    [[nodiscard]] const Problem& problem() const { return std::get<Problem>(content_); }

  private:
    std::variant<T, Problem> content_;
};

}  // namespace matrix
