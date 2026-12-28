#include <format>

#include "core/commands/handlers.hpp"
#include "core/project/parameters.hpp"
#include "core/settings/settings.hpp"
#include "core/units/expression.hpp"

namespace matrix {
namespace {

Outcome<Result> convert_unit(Session& session, const Json& inputs, Progress&) {
    const auto value =
        project::evaluate(inputs.at("value"), session.settings().value("parameters", Json::object()));
    if (!value) return value.problem();
    const std::string wanted = inputs.at("unit");
    // "MPa" is a unit. "N/cm2" is read as one of it.
    auto unit = units::parse_unit(wanted);
    if (!unit) {
        const auto one = project::evaluate("1 " + wanted, Json::object());
        if (!one) return unit.problem();
        unit = units::Unit{one.value().si, 0.0, one.value().unit.dimension, wanted};
    }
    const auto number = units::convert(value.value(), unit.value());
    if (!number) return number.problem();
    return Result{.value = {{"value", number.value()}, {"unit", wanted}, {"si", value.value().si}},
                  .warnings = {}};
}

Json to_json(const settings::SettingInfo& info) {
    const auto setting = settings::read_setting(info.name);
    Json json = {{"name", info.name}, {"page", info.page},         {"help", info.help},
                 {"kind", info.kind}, {"standard", info.standard}, {"choices", info.choices}};
    json["value"] = setting ? setting.value().value : info.standard;
    json["level"] = setting ? setting.value().level : "default";
    return json;
}

Outcome<Result> user_settings(Session&, const Json& inputs, Progress&) {
    if (inputs.contains("export")) {
        const auto done = settings::export_settings(inputs.at("export").get<std::string>());
        if (!done) return done.problem();
        return Result{.value = {{"settings", done.value()}}, .warnings = {}};
    }
    if (inputs.contains("import")) {
        const auto left_out = settings::import_settings(inputs.at("import").get<std::string>());
        if (!left_out) return left_out.problem();
        return Result{.value = {{"settings", settings::changed_settings().value()}},
                      .warnings = left_out.value()};
    }
    if (inputs.at("reset") == true && !inputs.contains("name")) {
        const auto changed = settings::changed_settings();
        if (!changed) return changed.problem();
        for (const auto& [name, unused] : changed.value().items()) {
            // Trust is taken back for one folder at a time, with TrustProject.
            if (name == "privacy.trusted_folders") continue;
            if (const auto done = settings::reset_setting(name); !done) return done.problem();
        }
        return Result{};
    }
    if (inputs.contains("name")) {
        const std::string name = inputs.at("name");
        const auto setting = inputs.at("reset") == true ? settings::reset_setting(name)
                             : inputs.contains("value") ? settings::write_setting(name, inputs.at("value"))
                                                        : settings::read_setting(name);
        if (!setting) return setting.problem();
        return Result{
            .value = {{"name", name}, {"value", setting.value().value}, {"level", setting.value().level}},
            .warnings = {}};
    }
    const auto changed = settings::changed_settings();
    if (!changed) return changed.problem();
    Json list = Json::array();
    for (const auto& info : settings::search_settings(inputs.value("search", ""))) {
        // As in export and reset, trusted folders are left to TrustProject.
        const bool differs = changed.value().contains(info.name) && info.name != "privacy.trusted_folders";
        if (inputs.at("changed") == true && !differs) continue;
        list.push_back(to_json(info));
    }
    return Result{.value = {{"settings", list}}, .warnings = {}};
}

}  // namespace

void add_setting_commands() {
    const std::string group = "Tools, clusters, and plugins";
    add_command({.name = "ConvertUnit",
                 .group = group,
                 .label = "Unit converter",
                 .help = "Gives a value in another unit",
                 .inputs = {{"value", "text", "Value or formula, such as 30 N/cm2"},
                            {"unit", "text", "The unit you want, such as MPa"}},
                 .needs_project = false,
                 .command_line = "matrix unit 30N/cm2 MPa",
                 .python = "mx.Q(\"30 N/cm²\").to(\"MPa\")"},
                convert_unit);
    add_command(
        {.name = "UserSettings",
         .group = group,
         .label = "Settings",
         .help = "Shows, searches, and changes your own settings",
         .inputs = {{"name", "text", "One setting, such as saving.mode", false},
                    {"value", "any", "Its new value", false},
                    {"reset", "flag", "Back to the default: this setting, or all of them", false, false},
                    {"search", "text", "Words in the name or the explanation", false},
                    {"changed", "flag", "Shows only settings that differ from the default", false, false},
                    {"export", "path", "Saves your settings to this file", false},
                    {"import", "path", "Reads settings from this file", false}},
         .needs_project = false,
         .command_line = "matrix settings export FILE",
         .python = "mx.settings.export(path)"},
        user_settings);
}

}  // namespace matrix
