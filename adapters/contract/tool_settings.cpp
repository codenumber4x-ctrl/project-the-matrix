#include "adapters/contract/tool_settings.hpp"

#include <format>

#include "core/files/atomic_write.hpp"
#include "core/files/yaml.hpp"

namespace matrix::adapters {

Outcome<Json> tool_settings_in(const std::string& text) {
    auto settings = yaml::read(text, kToolSettings);
    if (settings && settings.value().is_null()) return Json::object();
    if (settings && !settings.value().is_object()) {
        return Problem{"E-CONFIG", std::format("{} does not list tools", kToolSettings),
                       "Set a value again with: matrix tool set"};
    }
    return settings;
}

Outcome<Json> read_tool_settings(const std::filesystem::path& project_folder) {
    const auto file = project_folder / kToolSettings;
    if (!std::filesystem::exists(file)) return Json::object();
    const auto text = files::read_all(file);
    if (!text) return text.problem();
    return tool_settings_in(text.value());
}

}  // namespace matrix::adapters
