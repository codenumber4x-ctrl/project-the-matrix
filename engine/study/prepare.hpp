#pragma once

#include "adapters/contract/solver.hpp"
#include "core/links/engine_client.hpp"
#include "core/validation/study.hpp"

namespace matrix::engine {

/// A checked study with its own new folder, ready to be solved now or later.
struct Prepared {
    std::filesystem::path study_file;
    std::string text;  ///< of the study, as it was when it was checked
    validation::Reading reading;
    std::filesystem::path project;  ///< its folder, or empty
    std::filesystem::path folder;   ///< of the run
    std::shared_ptr<const adapters::Solver> solver{};
    bool go_on = false;                       ///< `folder` holds a run that did not reach its end
    std::vector<std::string> from_command{};  ///< fields that the order gave in place of the study
    Json solver_settings = Json::object();    ///< changed by the project
    Json versions = Json::object();           ///< of the tools
};

/// Checks everything that can be checked before meshing, and makes the folder of the run. Without a folder in
/// the order, it is a new one in runs/. E-CHECK when the study has mistakes, which are then in `mistakes`.
Outcome<Prepared> prepare(const links::StudyOrder& order, std::vector<validation::Mistake>& mistakes);

}  // namespace matrix::engine
