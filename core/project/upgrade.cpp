#include <format>

#include "core/project/project_io.hpp"

namespace matrix::project {
namespace {

/// One step for each earlier format. Format 0 is a project file without a number.
Outcome<std::string> to_next_format(const std::string& text, long from) {
    if (from == 0) return yaml::set(text, {"format"}, Json(1));
    return Problem{"E-VERSION", std::format("Format {} is not known", from), "Ask for a newer version"};
}

}  // namespace

long format_of(const std::string& project_text) {
    const auto root = yaml::read(project_text, kProjectFile);
    if (!root) return 0;
    const Json* format = yaml::find(root.value(), {"format"});
    return format != nullptr && format->is_number_integer() ? format->get<long>() : 0;
}

Outcome<std::filesystem::path> upgrade(const std::filesystem::path& folder) {
    auto texts = read_texts(folder);
    if (!texts) return texts.problem();
    std::string text = texts.value().at(kProjectFile);
    for (long format = format_of(text); format < kFormat; ++format) {
        auto next = to_next_format(text, format);
        if (!next) return next.problem();
        text = std::move(next.value());
    }
    std::filesystem::path target;
    for (int number = 1; target.empty() || std::filesystem::exists(target); ++number) {
        target = folder.parent_path() / std::format("{}-format{}{}{}", folder.stem().string(), kFormat,
                                                    number == 1 ? "" : std::format("-{}", number),
                                                    folder.extension().string());
    }
    if (const auto copied = copy_project(folder, target); !copied) return copied.problem();
    if (const auto saved = files::write_safely(target / kProjectFile, text); !saved) return saved.problem();
    return target;
}

}  // namespace matrix::project
