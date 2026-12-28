#pragma once

#include <filesystem>

#include "core/validation/study.hpp"

/// How a result was made. Results are passed on, so nothing here names a folder or the user of this computer.
namespace matrix::results {

/// From the folder with anatomy, the project, or the folder of the study. Else only the name of the file.
std::string without_home(const std::filesystem::path& path, const std::filesystem::path& study_folder,
                         const std::filesystem::path& project_folder);

/// {finished, credit, versions, computer}, for summary.json. `tools` has the version of each tool.
Json record_origin(const validation::Study& study, const Json& tools);

}  // namespace matrix::results
