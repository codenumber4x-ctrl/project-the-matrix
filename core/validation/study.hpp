#pragma once

#include <array>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "core/project/project.hpp"
#include "core/validation/save.hpp"
#include "core/validation/setup.hpp"

namespace matrix::validation {

/// A problem with its place in a settings file.
struct Mistake : Problem {
    int line = 0;       ///< from 1. 0: not known
    std::string field;  ///< such as mesh.size
    bool stops = true;  ///< else it is only a warning
};

/// A number of a material, and where it comes from.
struct Value {
    double si = 0.0;
    std::string text;
    std::string source;
    std::string uncertainty;
};

struct Condition {
    std::string kind;
    std::string where;
    std::array<double, 3> value{};  ///< m for a move, N for a load
};

/// A study file, with all values in SI units.
struct Study {
    std::string name;
    std::string description;
    std::string part;
    std::filesystem::path shape;
    std::string units;
    std::string credit;
    std::string mesher;
    std::map<std::string, std::string> mesher_own;  ///< settings in the words of the mesher
    double size_m = 0.0;                            ///< 0: chosen from the shape
    double max_change_m = 0.0;
    std::filesystem::path mesh_file;  ///< a finished mesh, in place of a size
    bool allow_holes = false;
    std::vector<std::pair<std::string, std::array<double, 2>>> regions;  ///< shares of the length
    std::string material;
    std::vector<std::string> models;
    std::map<std::string, Value> values;
    std::optional<std::array<double, 2>> valid_strain;  ///< what the values of the material stand for
    std::string fibres_start;
    std::string fibres_end;
    std::string step;
    std::string solver;
    std::vector<std::string> physics;
    std::vector<Condition> conditions;
    double activation = 0.0;
    int steps = 10;
    Save save;
    Json raw = nullptr;            ///< parts in the words of the solver, for its adapter
    std::string raw_name = "raw";  ///< the field of the step that holds them
    int cores = 1;
    double time_s = 3600.0;
    std::optional<Setup> setup;  ///< of a study with a list of parts. Then the fields above are empty

    [[nodiscard]] bool is_active() const;  ///< the material pulls along its fibres
};

struct Reading {
    Study study;
    std::vector<Mistake> problems;      ///< in the order of their lines
    std::vector<std::string> defaults;  ///< fields that the file leaves out

    [[nodiscard]] std::size_t mistakes() const;  ///< problems that stop a run
};

/// The project a study belongs to. A study may name the items of it. Without a project, both are empty.
struct Surroundings {
    std::filesystem::path folder;
    std::vector<Item> items;
};

/// Reads and checks a study file, but not the shapes and meshes it names. E-READ only when the file cannot be
/// read at all. Every other fault is one of the problems.
Outcome<Reading> read_study(const std::filesystem::path& file, const Surroundings& project = {});

/// Letters, digits, - and _ only, because the name of a study is also the name of a file and a folder.
bool is_file_name(const std::string& text);

/// Cores that this program may use.
int cores_here();

/// The folder with downloaded anatomy: $MATRIX_ANATOMY, or .anatomy in this folder or one above it.
std::filesystem::path anatomy_folder();

/// {code, text, fix, line, field, level}, the same names as in Python.
Json as_json(const Mistake& mistake);
Mistake mistake_from_json(const Json& mistake);
/// For people, in one line: its place if that is known, what is wrong, and what to do.
std::string as_text(const Mistake& mistake);
Json as_json(const Reading& reading);

/// What a study may need to know of items, for sending them to the engine.
Json items_as_json(const std::vector<Item>& items);
std::vector<Item> items_from_json(const Json& items);

}  // namespace matrix::validation
