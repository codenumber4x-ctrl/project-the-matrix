#include "adapters/openfoam/features.hpp"

#include <algorithm>
#include <format>
#include <map>
#include <set>

#include "adapters/openfoam/flow_case.hpp"
#include "adapters/openfoam/run.hpp"
#include "core/files/atomic_write.hpp"

namespace fs = std::filesystem;

namespace matrix::openfoam {
namespace {

constexpr const char* kWrong = "aNameThatNobodyHas";
/// Function objects lie in libraries that a case must name. Our cases name those that a user chooses.
const std::vector<std::string> kLibraries{
    "atmosphericModels",        "fieldFunctionObjects",          "forces",   "utilityFunctionObjects",
    "solverFunctionObjects",    "initialisationFunctionObjects", "sampling", "phaseFunctionObjects",
    "lagrangianFunctionObjects"};

std::vector<std::string> words_of(std::string_view text) {
    std::vector<std::string> words;
    std::string word;
    for (const char c : text) {
        if (std::string_view(" \t\r\n").find(c) == std::string_view::npos) {
            word += c;
        } else if (!word.empty()) {
            words.push_back(std::exchange(word, {}));
        }
    }
    if (!word.empty()) words.push_back(word);
    return words;
}

/// A place in a tiny case where a wrong name makes the solver list the right ones.
struct Question {
    const char* kind;
    const char* file;
    Json entries;
    bool steady = false;
};

std::vector<Question> questions() {
    const std::string wrong = kWrong;
    const auto pressure = [](Json solver) {
        return Json{{"solvers", {{"\"(p|p_rgh)\"", std::move(solver)}}}};
    };
    const auto speed = [](Json solver) {
        return Json{
            {"solvers",
             {{"\"(U|T|k|omega|epsilon|nuTilda|R|f|v2|ReThetat|gammaInt|kt|kl).*\"", std::move(solver)}}}};
    };
    const auto scheme = [](const char* group, const char* name, const std::string& value) {
        return Json{{group, {{name, value}}}};
    };
    constexpr const char* schemes = "system/fvSchemes";
    constexpr const char* solution = "system/fvSolution";
    return {{kinds::kTime, schemes, scheme("ddtSchemes", "default", wrong)},
            {kinds::kGradient, schemes, scheme("gradSchemes", "default", wrong)},
            {kinds::kCarrying, schemes, scheme("divSchemes", "div(phi,U)", wrong + " linear")},
            {kinds::kInterpolation, schemes, scheme("divSchemes", "div(phi,U)", "Gauss " + wrong)},
            {kinds::kLaplacian, schemes, scheme("laplacianSchemes", "default", wrong + " linear corrected")},
            {kinds::kNormal, schemes, scheme("laplacianSchemes", "default", "Gauss linear " + wrong)},
            {kinds::kDistance, schemes, scheme("wallDist", "method", wrong)},
            {kinds::kEquations, solution, pressure({{"solver", wrong}})},
            {kinds::kEquations, solution, speed({{"solver", wrong}})},
            {kinds::kPreconditioner, solution, pressure({{"solver", "PCG"}, {"preconditioner", wrong}})},
            {kinds::kPreconditioner, solution, speed({{"preconditioner", wrong}})},
            {kinds::kSmoother, solution, pressure({{"smoother", wrong}})},
            {kinds::kSmoother, solution, speed({{"solver", "smoothSolver"}, {"smoother", wrong}})},
            {kinds::kFluid, "constant/transportProperties", {{"transportModel", wrong}}}};
}

/// Air through an empty box of eight cells, with an averaged model, so that every setting is read.
FlowCase tiny_case() {
    FlowCase flow;
    flow.space.averaged = true;
    flow.space.size_m = 0.5;
    flow.space.sides = {{validation::kInlet, "inlet"},
                        {validation::kOutlet, "outlet"},
                        {"y_low", "wall"},
                        {"y_high", "wall"},
                        {"z_low", "wall"},
                        {"z_high", "wall"}};
    for (const auto& side : flow.space.sides) flow.patches.push_back({side.name, "", side.name, side.kind});
    flow.box.high = {1.0, 1.0, 1.0};
    flow.fluid = {{"density", 1.0}, {"viscosity", 1e-3}};
    validation::SetupCondition speed;
    speed.kind = "speed";
    speed.where = {validation::kInlet};
    speed.value = {1.0, 0.0, 0.0};
    flow.conditions = {speed};
    flow.end_s = 1e-3;
    flow.steps = 1;
    flow.stages = {{1e-3, 1e-3}};
    return flow;
}

/// The descriptions of all types of this version, by the name that is typed in a case.
class Heads {
  public:
    explicit Heads(const fs::path& include) {
        std::error_code failed;
        for (fs::recursive_directory_iterator file(include, failed), end; file != end;
             file.increment(failed)) {
            if (file->path().extension() != ".H" || !file->is_regular_file()) continue;
            auto text = files::read_all(file->path());
            if (text) add(text.value(), file->path().string());
        }
    }

    /// `hint` is part of the path or of the name of the class. Several kinds use the same name.
    [[nodiscard]] const std::string* find(const std::string& name,
                                          const std::vector<std::string>& hints) const {
        const auto [from, to] = by_name_.equal_range(name);
        for (const auto& hint : hints) {
            for (auto one = from; one != to; ++one) {
                if (one->second.path.find(hint) != std::string::npos) return &one->second.text;
            }
        }
        return nullptr;
    }

  private:
    struct Head {
        std::string path, text;
    };
    void add(const std::string& text, const std::string& path) {
        for (const std::string_view mark : {"TypeName(\"", "TypeNameNoDebug(\""}) {
            const auto at = text.find(mark);
            if (at == std::string::npos) continue;
            const auto start = at + mark.size();
            const auto name = text.substr(start, text.find('"', start) - start);
            by_name_.emplace(name, Head{path, text.substr(0, text.find("#ifndef"))});
            return;
        }
    }
    std::multimap<std::string, Head> by_name_;
};

std::vector<std::string> hints_for(const std::string& kind) {
    static const std::map<std::string, std::vector<std::string>> all{
        {kinds::kCondition, {"FvPatchField", "FvPatchScalarField", "FvPatchVectorField", "PatchField"}},
        {kinds::kTurbulence, {"turbulenceModels", "TurbulenceModels", "/RAS", "/LES"}},
        {kinds::kFluid, {"viscosityModels", "transportModels"}},
        {kinds::kFunction, {"functionObjects", "FunctionObjects", "forces", "sampling"}},
        {kinds::kSource, {"fvOptions"}},
        {kinds::kTime, {"DdtScheme"}},
        {kinds::kGradient, {"Grad.H", "GradScheme", "gradScheme"}},
        {kinds::kCarrying, {"ConvectionScheme"}},
        {kinds::kLaplacian, {"LaplacianScheme"}},
        {kinds::kNormal, {"SnGrad"}},
        {kinds::kInterpolation, {"/finiteVolume/"}},
        {kinds::kDistance, {"DistMethod", "PatchDist", "patchDist"}},
        {kinds::kEquations, {"Solver.H", "PCG", "PBiCG", "PPCG", "FPCG", "PPCR"}},
        {kinds::kPreconditioner, {"Preconditioner"}},
        {kinds::kSmoother, {"Smoother"}}};
    const auto found = all.find(kind);
    return found == all.end() ? std::vector<std::string>{} : found->second;
}

/// The folder with the programs may be a link into the package.
fs::path include_of(const fs::path& bin) {
    std::error_code failed;
    return fs::canonical(bin, failed).parent_path() / "include";
}

class Asking {
  public:
    Asking(fs::path bin, fs::path scratch)
        : task_{std::move(bin), scratch / kCaseFolder, scratch / "printed.txt"},
          heads_(include_of(task_.bin)),
          scratch_(std::move(scratch)) {}

    Outcome<std::vector<Json>> all() {
        const auto flow = tiny_case();
        if (const auto made = write_case_folder(flow, scratch_); !made) return made.problem();
        if (const auto cells = make_cells(task_, false); !cells) return cells.problem();
        if (auto problem = ask_lists()) return *problem;
        for (const auto& question : questions()) {
            if (auto problem = ask(flow, question)) return *problem;
        }
        if (auto problem = add_programs()) return *problem;
        std::vector<Json> list;
        for (auto& [key, feature] : found_) list.push_back(std::move(feature));
        return list;
    }

  private:
    std::string printed() {
        const auto text = files::read_all(task_.messages);
        std::error_code ignored;
        fs::remove(task_.messages, ignored);
        return text ? text.value() : "";
    }

    void add(const std::string& kind, const std::string& name, const std::string& group = "") {
        auto& feature = found_[kind + "/" + name];
        if (!feature.is_null()) {
            if (!group.empty() && feature["group"] != group) feature["group"] = "any";
            return;
        }
        const auto* head = heads_.find(name, hints_for(kind));
        feature = {{"name", name},
                   {"kind", kind},
                   {"group", group},
                   {"help", head == nullptr ? "" : help_in(*head)},
                   {"settings", head == nullptr ? std::vector<Json>{} : settings_in(*head)}};
    }

    std::optional<Problem> ask_lists() {
        struct List {
            const char* option;
            const char* kind;
            const char* group;
        };
        for (const auto& [option, kind, group] :
             {List{"-listScalarBCs", kinds::kCondition, "number"},
              List{"-listVectorBCs", kinds::kCondition, "vector"},
              List{"-listFunctionObjects", kinds::kFunction, ""}, List{"-listFvOptions", kinds::kSource, ""},
              List{"-listTurbulenceModels", kinds::kTurbulence, ""}}) {
            std::vector<std::string> arguments{option};
            for (const auto& library : kLibraries) arguments.insert(arguments.end(), {"-lib", library});
            printed();
            if (const auto done = run_task(task_, "pimpleFoam", arguments); !done) return done.problem();
            const auto names = names_in(printed());
            if (names.empty()) {
                return Problem{"E-TOOL", std::format("OpenFOAM did not list its features for {}", option),
                               std::string("Get it again: ") + kGet};
            }
            for (const auto& name : names) add(kind, name, group);
        }
        return std::nullopt;
    }

    std::optional<Problem> ask(FlowCase flow, const Question& question) {
        std::error_code ignored;
        for (const char* folder : {"0", "system"}) fs::remove_all(task_.case_folder / folder, ignored);
        for (const char* file : {"transportProperties", "turbulenceProperties"}) {
            fs::remove(task_.case_folder / "constant" / file, ignored);
        }
        flow.own = {{question.file, question.entries}};
        if (const auto made = write_case_folder(flow, scratch_); !made) return made.problem();
        printed();
        static_cast<void>(run_task(task_, flow.application()));  // it must fail
        const auto names = names_in(printed());
        if (names.empty()) {
            return Problem{"E-TOOL",
                           std::format("OpenFOAM did not list its features of the kind {}", question.kind),
                           std::string("Get it again: ") + kGet};
        }
        for (const auto& name : names) add(question.kind, name);
        return std::nullopt;
    }

    /// Its solvers and its tools for cases, which run on a folder with a case.
    std::optional<Problem> add_programs() {
        std::error_code failed;
        const auto& bin = task_.bin;
        for (const auto& entry : fs::directory_iterator(bin, failed)) {
            const auto name = entry.path().filename().string();
            if (!entry.is_regular_file() || !is_foam_program(entry.path())) continue;
            found_[std::string(kinds::kProgram) + "/" + name] = {
                {"name", name},
                {"kind", kinds::kProgram},
                {"group",
                 name.ends_with("Foam") && name.find("ToFoam") == std::string::npos ? "solver" : "utility"},
                {"help", ""},
                {"settings",
                 {{{"name", "arguments"}, {"type", "text"}, {"help", "As typed behind its name"}}}}};
        }
        return std::nullopt;
    }

    /// The package puts other programs into the same folder.
    static bool is_foam_program(const fs::path& path) {
        const auto text = files::read_all(path);
        return text &&
               text.value().starts_with(
                   "\x7f"
                   "ELF") &&
               text.value().find("libOpenFOAM.so") != std::string::npos;
    }

    Task task_;
    Heads heads_;
    fs::path scratch_;
    std::map<std::string, Json> found_;
};

std::string trimmed(const std::string& text) {
    const auto start = text.find_first_not_of(" \t\r\n");
    return start == std::string::npos ? "" : text.substr(start, text.find_last_not_of(" \t\r\n") + 1 - start);
}

/// Rows may be cut in two by a comment: "| wall <!--" and, on the next line, "--> value |".
std::string without_comments(std::string text) {
    for (auto start = text.find("<!--"); start != std::string::npos; start = text.find("<!--", start)) {
        const auto end = text.find("-->", start);
        if (end == std::string::npos) break;
        text.erase(start, end + 3 - start);
    }
    return text;
}

std::string type_of(const std::string& word) {
    if (word == "scalar") return "number";
    if (word == "label" || word == "int") return "whole";
    if (word == "bool" || word == "Switch") return "flag";
    if (word == "vector") return "3 numbers";
    return "text";
}

}  // namespace

std::vector<std::string> names_in(const std::string& printed) {
    auto start = printed.find("Valid ");
    if (start != std::string::npos) {
        start = printed.find(':', start);
    } else {
        start = printed.find("// * * *");  // the end of what each program says of itself
        start = start == std::string::npos ? 0 : printed.find('\n', start);
    }
    if (start == std::string::npos) return {};
    // One list, or several with a title each, as for models of whirls: "RAS 21(kEpsilon ...)"
    std::vector<std::string> names;
    while ((start = printed.find('(', start)) != std::string::npos) {
        const auto end = printed.find(')', start);
        if (end == std::string::npos) break;
        for (auto& word : words_of(std::string_view(printed).substr(start + 1, end - start - 1))) {
            names.push_back(std::move(word));
        }
        start = end;
        if (printed.find("Valid ") != std::string::npos) break;
    }
    return names;
}

std::vector<Json> settings_in(const std::string& header) {
    std::vector<Json> settings;
    const auto start = header.find("\\table"), end = header.find("\\endtable");
    if (start == std::string::npos || end == std::string::npos || end < start) return settings;
    std::string text = without_comments(header.substr(start + 6, end - start - 6)) + "\n";
    std::vector<std::string> titles;
    for (std::size_t from = 0, to = 0; (to = text.find('\n', from)) != std::string::npos; from = to + 1) {
        std::vector<std::string> cells;
        const auto line = text.substr(from, to - from) + "|";
        for (std::size_t a = 0, b = 0; (b = line.find('|', a)) != std::string::npos; a = b + 1) {
            cells.push_back(trimmed(line.substr(a, b - a)));
        }
        if (cells.size() < 3 || cells[0].empty()) continue;
        if (titles.empty()) {
            titles = cells;
            continue;
        }
        const auto cell = [&](std::initializer_list<const char*> names) -> std::string {
            for (std::size_t n = 0; n < std::min(titles.size(), cells.size()); ++n) {
                for (const auto* name : names) {
                    if (titles[n].starts_with(name)) return cells[n];
                }
            }
            return "";
        };
        const auto needed = cell({"Req"});
        Json setting{{"name", cells[0]}, {"type", type_of(cell({"Type"}))}, {"help", cell({"Desc"})}};
        if (const auto standard = cell({"Default", "Dflt", "Deflt"}); !standard.empty() && standard != "-") {
            setting["standard"] = standard;
        }
        setting["needed"] = needed.starts_with("y");
        if (cells[0] != "type") settings.push_back(std::move(setting));
    }
    return settings;
}

std::string help_in(const std::string& header) {
    const auto start = header.find("\nDescription\n");
    if (start == std::string::npos) return "";
    std::string all;
    for (std::size_t from = start + 13, to = 0; (to = header.find('\n', from)) != std::string::npos;
         from = to + 1) {
        const auto line = header.substr(from, to - from);
        const auto words = trimmed(line);
        if (words.empty() && !all.empty()) break;  // only the first part
        if (!line.empty() && line[0] != ' ') break;
        if (words.starts_with('\\') || words.empty()) continue;
        all += (all.empty() ? "" : " ") + words;
    }
    return all;
}

Outcome<std::vector<Json>> ask_features(const fs::path& bin, const fs::path& scratch) {
    return Asking(bin, scratch).all();
}

}  // namespace matrix::openfoam
