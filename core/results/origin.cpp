#include "core/results/origin.hpp"

#include <gnu/libc-version.h>
#include <sys/utsname.h>
#include <unistd.h>

#include <algorithm>
#include <chrono>
#include <format>

namespace matrix::results {

namespace fs = std::filesystem;

namespace {

bool lies_in(const fs::path& path, const fs::path& folder) {
    return !folder.empty() && std::ranges::mismatch(folder, path).in1 == folder.end();
}

Json computer_facts(int cores_used) {
    utsname system{};
    ::uname(&system);
    return {{"system", std::format("{}-{}-{}-with-glibc{}", system.sysname, system.release, system.machine,
                                   ::gnu_get_libc_version())},
            {"cores", ::sysconf(_SC_NPROCESSORS_ONLN)},
            {"cores_used", cores_used}};
}

/// In UTC, as 2026-12-28T09:30:00+00:00
std::string time_now() {
    const auto now = std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());
    return std::format("{:%FT%T}+00:00", now);
}

/// No Python takes part in a run. Both names stay, because older results have them.
Json versions_with(const Json& tools) {
    Json versions{{"matrix", MATRIX_VERSION}, {"python", "not used"}, {"numpy", "not used"}};
    versions.update(tools);
    return versions;
}

}  // namespace

std::string without_home(const fs::path& path, const fs::path& study_folder, const fs::path& project_folder) {
    if (const auto anatomy = validation::anatomy_folder(); lies_in(path, anatomy)) {
        return "$MATRIX_ANATOMY/" + path.lexically_relative(anatomy).string();
    }
    for (const auto& folder : {project_folder, study_folder}) {
        if (lies_in(path, folder)) return path.lexically_relative(folder).string();
    }
    return path.filename().string();
}

Json record_origin(const validation::Study& study, const Json& tools) {
    return {{"finished", time_now()},
            {"credit", study.credit},
            {"versions", versions_with(tools)},
            {"computer", computer_facts(study.cores)}};
}

}  // namespace matrix::results
