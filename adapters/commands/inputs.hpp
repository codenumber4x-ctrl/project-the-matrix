#pragma once

#include <vector>

#include "core/commands/session.hpp"
#include "core/geometry/single_file.hpp"

/// What the commands for files, parts, and meshes share. Paths are from the current folder.
namespace matrix::commands {

/// Text, or empty if it was left out.
std::string text_of(const Json& inputs, const std::string& name);
/// One word or a list of them.
std::vector<std::string> list_of(const Json& inputs, const std::string& name);
/// A quantity in SI units above zero, or 0 if it was left out.
Outcome<double> above_zero(const Json& inputs, const std::string& name, const units::Dimension& dimension);
/// The unit of a file, if one was given.
Outcome<std::optional<units::Unit>> unit_in(const Json& inputs, const std::string& name);

/// Settings that every command with a mesher has.
std::vector<InputInfo> mesh_inputs();
/// The given one, or that of the user's settings, or the first one we have.
Outcome<geometry::MesherInfo> wanted_mesher(const Json& inputs);
Outcome<geometry::MeshOptions> mesh_options(const Json& inputs, const Progress& progress);
std::vector<InputInfo> repair_inputs();
Outcome<geometry::RepairOptions> repair_options(const Json& inputs);
InputInfo units_input();
/// Choices for a written file. The name of its unit differs between commands.
std::vector<InputInfo> format_inputs(const std::string& unit_name);

Json rows(const std::vector<Problem>& problems);
Json facts_of(const geometry::SurfaceReport& report);
Json facts_of(const geometry::FileCheck& check);
Json facts_of(const geometry::MeshedShape& made);
Json facts_of(const geometry::RepairReport& report);
Json facts_of(const geometry::ExportReport& report);

/// Reports without a listener are lost.
void tell(const Progress& progress, double share, const std::string& text);

}  // namespace matrix::commands
