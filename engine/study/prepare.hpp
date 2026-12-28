#pragma once

#include "adapters/contract/solver.hpp"
#include "core/links/engine_client.hpp"
#include "core/validation/study.hpp"

namespace matrix::engine {

/// What a run needs to go on later, in its folder. Only for studies that save.
struct GoOn {
    static constexpr const char* kFile = "go_on.json";
    links::StudyOrder order;
    std::vector<std::string> solver_files;
    Json mesh;  ///< its facts, for the summary
};

/// A checked study with its own new folder, ready to be solved now or later.
struct Prepared {
    std::filesystem::path study_file;
    std::string text;  ///< of the study, as it was when it was checked
    validation::Reading reading;
    std::filesystem::path project;  ///< its folder, or empty
    std::filesystem::path folder;   ///< of the run
    std::shared_ptr<const adapters::Solver> solver{};
    links::StudyOrder order{};
    std::optional<GoOn> go_on{};              ///< notes of the first part of this run
    std::vector<std::string> from_command{};  ///< fields that the order gave in place of the study
    Json solver_settings = Json::object();    ///< changed by the project
    Json versions = Json::object();           ///< of the tools
};

/// Checks everything that can be checked before meshing, and makes the folder of the run. Without a folder in
/// the order, it is a new one in runs/. E-CHECK when the study has mistakes, which are then in `mistakes`.
Outcome<Prepared> prepare(const links::StudyOrder& order, std::vector<validation::Mistake>& mistakes);

/// Beside the results, for prepare_to_go_on.
std::optional<Problem> write_go_on(const GoOn& notes, const std::filesystem::path& folder);

/// A run in this folder that did not reach its end, ready to go on. E-CHECKPOINT when it saved nothing, or
/// when its study was changed since.
Outcome<Prepared> prepare_to_go_on(const std::filesystem::path& folder,
                                   std::vector<validation::Mistake>& mistakes);

}  // namespace matrix::engine
