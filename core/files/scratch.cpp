#include "core/files/scratch.hpp"

#include <stdlib.h>

#include <cerrno>
#include <cstring>
#include <format>
#include <string>
#include <system_error>

namespace matrix::files {

Outcome<ScratchFolder> ScratchFolder::make() {
    const char* set = std::getenv("TMPDIR");
    const std::filesystem::path place = set != nullptr && *set != '\0' ? set : "/tmp";
    std::string name = (place / "matrix-XXXXXX").string();
    if (::mkdtemp(name.data()) == nullptr) {
        return Problem{
            "E-DISK",
            std::format("No temporary folder could be made in {}: {}", place.string(), std::strerror(errno)),
            "Set TMPDIR to a folder in which you may write"};
    }
    return ScratchFolder(std::filesystem::absolute(name));
}

ScratchFolder::ScratchFolder() : ScratchFolder(std::move(make().value())) {}

ScratchFolder::~ScratchFolder() {
    if (path_.empty()) return;  // handed on to another object
    std::error_code ignored;
    std::filesystem::remove_all(path_, ignored);
}

}  // namespace matrix::files
