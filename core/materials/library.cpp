// The first material. Every value has a source, and what was assumed rather than measured says so.
#include <format>

#include "core/commands/closest.hpp"
#include "core/files/yaml.hpp"
#include "core/materials/material.hpp"

namespace matrix::materials {
namespace {

const char* const kLibrary[] = {
    R"(name: compact bone
version: 1
density:
  value: 1900 kg/m^3
  source: https://doi.org/10.1016/j.jmbbm.2008.08.005 (one human femur, table 1, all places)
  uncertainty: 70 kg/m^3
mechanical:
  model: neo-Hookean
  parameters:
    youngs_modulus:
      value: 19.9 GPa
      source: https://doi.org/10.1016/S0021-9290(03)00257-4 (human femoral shaft, 34 donors, without its pores)
      uncertainty: 1.8 GPa
    poisson_ratio:
      value: 0.3
      source: Assumed. Common in models of bone, not measured here
)"};

std::string name_of(const std::string& text) { return yaml::read(text, "library").value().at("name"); }

}  // namespace

std::vector<std::string> library_names() {
    std::vector<std::string> names;
    for (const char* text : kLibrary) names.push_back(name_of(text));
    return names;
}

Outcome<std::string> library_text(const std::string& name) {
    for (const char* text : kLibrary) {
        if (name_of(text) == name) return std::string(text);
    }
    return Problem{"E-NOTFOUND",
                   std::format("There is no material \"{}\"{}", name, did_you_mean(name, library_names())),
                   "Choose one from the library, or make one with EditMaterial"};
}

}  // namespace matrix::materials
