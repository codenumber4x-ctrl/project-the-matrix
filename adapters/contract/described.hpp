#pragma once

#include <string>
#include <vector>

#include "adapters/contract/adapter.hpp"

namespace matrix::adapters {

/// A tool that needs no code of ours: what to start, and with which arguments.
struct Description {
    /// {source}, {target}, and {settings} are filled in. Without {target}, the new file gets what was
    /// printed.
    struct Function {
        std::string name;
        std::string does;
        std::vector<std::string> arguments;
    };
    ToolCard card;
    std::vector<std::string> ask_version;  ///< arguments. Empty: read from the file "commit" of its build
    std::vector<std::string> ask_options;  ///< arguments that make it print its options
    std::vector<Json> options;             ///< settings, in place of asking
    std::vector<Function> functions;
};

/// Reads plugin.yaml in this folder. plugins/clang-format shows an example.
Outcome<Description> read_description(const std::filesystem::path& folder);

/// Finds the options in what a program prints for --help, as catalogue settings.
std::vector<Json> read_options(const std::string& help);

class DescribedTool : public Adapter {
  public:
    explicit DescribedTool(Description about) : Adapter(about.card), about_(std::move(about)) {}
    [[nodiscard]] Outcome<std::string> version() const override;
    [[nodiscard]] Outcome<Catalogue> describe() const override;
    [[nodiscard]] Outcome<Result> call(const Call& call, const Json& feature,
                                       Progress& progress) const override;

  private:
    [[nodiscard]] Outcome<std::string> ask(const std::vector<std::string>& arguments) const;
    Description about_;
};

/// The exact source that a tool of ours was built from, or empty.
std::string commit_of(const std::filesystem::path& program);

}  // namespace matrix::adapters
