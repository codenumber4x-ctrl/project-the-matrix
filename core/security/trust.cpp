#include "core/security/trust.hpp"

#include <algorithm>

namespace matrix {
namespace {

const std::string kSetting = "privacy.trusted_folders";

/// Links are followed, so that a link inside a trusted folder does not make its target trusted.
std::string real_path(const std::filesystem::path& path) {
    std::error_code failed;
    auto real = std::filesystem::weakly_canonical(path, failed);
    if (failed) real = std::filesystem::absolute(path).lexically_normal();
    std::string text = real.string();
    while (text.size() > 1 && text.ends_with('/')) text.pop_back();
    return text;
}

}  // namespace

bool is_trusted(const std::filesystem::path& project) {
    const std::string wanted = real_path(project) + "/";
    const Json folders = settings::value_of(kSetting);
    return std::ranges::any_of(folders, [&](const Json& folder) {
        return folder.is_string() && wanted.starts_with(real_path(folder.get<std::string>()) + "/");
    });
}

Outcome<settings::Setting> trust_project(const std::filesystem::path& project, bool trusted) {
    const auto present = settings::read_setting(kSetting);
    if (!present) return present;
    const std::string folder = real_path(project);
    Json folders = Json::array();
    for (const auto& entry : present.value().value) {
        if (entry != folder) folders.push_back(entry);
    }
    if (trusted) folders.push_back(folder);
    if (!trusted && !folders.empty()) {
        for (const auto& entry : folders) {
            if ((folder + "/").starts_with(entry.get<std::string>() + "/")) {
                return Problem{"E-INPUT", "It is trusted because it lies in " + entry.get<std::string>(),
                               "Move the project, or stop trusting that folder"};
            }
        }
    }
    return settings::write_setting(kSetting, folders);
}

}  // namespace matrix
