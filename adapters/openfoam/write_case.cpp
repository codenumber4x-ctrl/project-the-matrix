#include <algorithm>
#include <cmath>
#include <format>
#include <numbers>

#include "adapters/openfoam/dictionary.hpp"
#include "adapters/openfoam/flow_case.hpp"
#include "core/files/atomic_write.hpp"

namespace fs = std::filesystem;

namespace matrix::openfoam {
namespace {

using geometry::Point;
using validation::SetupCondition;

std::string number(double value) { return std::format("{}", value); }
std::string vector(const std::array<double, 3>& v) { return std::format("({} {} {})", v[0], v[1], v[2]); }
std::string same(const std::string& value) { return "uniform " + value; }
/// OpenFOAM lists powers of kg, m, s, K, mol, A, cd.
std::string dimensions(int kg, int m, int s, int kelvin = 0) {
    return std::format("[{} {} {} {} 0 0 0]", kg, m, s, kelvin);
}

bool is_opening(const Patch& patch) {
    return patch.kind == "inlet" || patch.kind == "outlet" || patch.kind == "open";
}

// ---- Values on the sides ----

/// Share of the value at each time. A smooth curve becomes many straight pieces.
std::vector<std::array<double, 2>> pieces_of(const validation::SetupCurve& curve) {
    std::vector<std::array<double, 2>> all;
    const auto& points = curve.points;
    for (std::size_t n = 0; n < points.size(); ++n) {
        if (n > 0 && curve.shape == "steps") {
            all.push_back({points[n][0] - 1e-9 * (points[n][0] - points[n - 1][0]), points[n - 1][1]});
        } else if (n > 0 && curve.shape == "smooth") {
            for (int k = 1; k < 16; ++k) {
                const double t = k / 16.0, s = 0.5 - 0.5 * std::cos(std::numbers::pi * t);
                all.push_back({std::lerp(points[n - 1][0], points[n][0], t),
                               std::lerp(points[n - 1][1], points[n][1], s)});
            }
        }
        all.push_back(points[n]);
    }
    return all;
}

/// A number or vector, or a table of them over time. Without a curve, the value acts from the start.
class Given {
  public:
    Given(const FlowCase& flow, const SetupCondition& one, double factor) : factor_(factor), one_(one) {
        for (const auto& curve : flow.curves) {
            if (curve.name == one.over_time && !flow.steady) pieces_ = pieces_of(curve);
        }
    }
    [[nodiscard]] bool changes() const { return !pieces_.empty(); }
    [[nodiscard]] std::string at_start() const { return text(changes() ? pieces_.front()[1] : 1.0); }
    /// As OpenFOAM's Function1
    [[nodiscard]] std::string over_time() const {
        if (!changes()) return "constant " + text(1.0);
        std::string table = "table (";
        for (const auto& [time, share] : pieces_) table += std::format("({} {}) ", time, text(share));
        return table + ")";
    }
    /// A boundary condition that keeps the value
    [[nodiscard]] Json fixed() const {
        if (!changes()) return {{"type", "fixedValue"}, {"value", same(at_start())}};
        return {{"type", "uniformFixedValue"}, {"uniformValue", over_time()}, {"value", same(at_start())}};
    }

  private:
    [[nodiscard]] std::string text(double share) const {
        const double f = share * factor_;
        if (one_.value.size() == 3) return vector({f * one_.value[0], f * one_.value[1], f * one_.value[2]});
        return number(one_.value.empty() ? 0.0 : f * one_.value[0]);
    }

    double factor_;
    const SetupCondition& one_;
    std::vector<std::array<double, 2>> pieces_{};
};

Json with_start(Json condition, const std::string& start) {
    condition["value"] = same(start);
    return condition;
}

Json velocity_at(const FlowCase& flow, const Patch& patch) {
    const auto* given = flow.condition(patch, {"speed", "flow_rate", "pressure", "still", "slip"});
    const std::string kind = given == nullptr ? "" : given->kind;
    if (kind == "speed") return Given(flow, *given, 1.0).fixed();
    if (kind == "slip") return {{"type", "slip"}};
    if (kind == "flow_rate") {
        const bool out = patch.kind == "outlet";
        return {{"type", out ? "flowRateOutletVelocity" : "flowRateInletVelocity"},
                {"volumetricFlowRate", Given(flow, *given, 1.0).over_time()},
                {"value", same("(0 0 0)")}};
    }
    if (is_opening(patch)) return with_start({{"type", "pressureInletOutletVelocity"}}, "(0 0 0)");
    return {{"type", "noSlip"}};
}

Json pressure_at(const FlowCase& flow, const Patch& patch) {
    const auto* given = flow.condition(patch, {"speed", "flow_rate", "pressure", "still", "slip"});
    if (given != nullptr && given->kind == "pressure") {
        return Given(flow, *given, 1.0 / flow.value("density")).fixed();
    }
    if (is_opening(patch) && given == nullptr) return {{"type", "fixedValue"}, {"value", same("0")}};
    if (!flow.has_heat) return {{"type", "zeroGradient"}};
    return {{"type", "fixedFluxPressure"}, {"rho", "rhok"}, {"value", same("0")}};
}

Json temperature_at(const FlowCase& flow, const Patch& patch) {
    const auto start = number(flow.space.start_K);
    const auto* given = flow.condition(patch, {"temperature", "heat_flux"});
    if (given != nullptr && given->kind == "temperature") return Given(flow, *given, 1.0).fixed();
    if (given != nullptr) {
        return {{"type", "atmTurbulentHeatFluxTemperature"},
                {"heatSource", "flux"},
                {"alphaEff", "alphaEff"},
                {"Cp0", number(flow.value("density") * flow.value("heat_capacity"))},
                {"q", Given(flow, *given, 1.0).over_time()},
                {"value", same(start)}};
    }
    if (!is_opening(patch)) return {{"type", "zeroGradient"}};
    return {{"type", "inletOutlet"}, {"inletValue", same(start)}, {"value", same(start)}};
}

// ---- Fields ----

struct FieldFile {
    std::string name, kind, dimensions, start;
    std::map<std::string, Json> sides{};  ///< by the word of the patch
};

/// Whirls of 5 % of the speed that comes in, and of 7 % of the width of the space.
struct Whirls {
    double k = 0.0, omega = 0.0, epsilon = 0.0, spalart = 0.0;
};

double typical_speed(const FlowCase& flow) {
    double fastest = 0.0;
    const auto& low = flow.box.low;
    const auto& high = flow.box.high;
    double area = 1.0;
    for (std::size_t axis = 0; axis < 3; ++axis)
        area *= axis == flow.space.axis ? 1.0 : high[axis] - low[axis];
    for (const auto& one : flow.conditions) {
        double size = 0.0;
        for (const double part : one.value) size = std::hypot(size, part);
        if (one.kind == "speed") fastest = std::max(fastest, size);
        if (one.kind == "flow_rate") fastest = std::max(fastest, size / area);
        if (one.kind == "pressure")
            fastest = std::max(fastest, std::sqrt(2.0 * size / flow.value("density")));
    }
    return std::max(fastest, 1e-3);
}

Whirls whirls_of(const FlowCase& flow) {
    double width = 1e300;
    for (std::size_t axis = 0; axis < 3; ++axis) {
        if (axis != flow.space.axis) width = std::min(width, flow.box.high[axis] - flow.box.low[axis]);
    }
    const double slow = 0.05 * typical_speed(flow), size = 0.07 * width, c = 0.09;
    const double k = 1.5 * slow * slow;
    return {k, std::sqrt(k) / (std::pow(c, 0.25) * size), std::pow(c, 0.75) * std::pow(k, 1.5) / size,
            std::sqrt(1.5) * slow * size};
}

/// All models of whirls find their fields, so that a user may choose any of them.
std::vector<FieldFile> whirl_fields(const FlowCase& flow) {
    const auto whirls = whirls_of(flow);
    struct Row {
        const char* name;
        std::string dimensions;
        double start;
        Json wall;
    };
    const std::vector<Row> rows{
        {"k", dimensions(0, 2, -2), whirls.k, {{"type", "kqRWallFunction"}}},
        {"omega", dimensions(0, 0, -1), whirls.omega, {{"type", "omegaWallFunction"}}},
        {"epsilon", dimensions(0, 2, -3), whirls.epsilon, {{"type", "epsilonWallFunction"}}},
        {"nuTilda", dimensions(0, 2, -1), whirls.spalart, {{"type", "fixedValue"}}},
        {"nut", dimensions(0, 2, -1), 0.0, {{"type", "nutUSpaldingWallFunction"}}}};
    std::vector<FieldFile> all;
    for (const auto& row : rows) {
        const auto start = number(row.start);
        FieldFile field{row.name, "volScalarField", row.dimensions, same(start)};
        const bool found_later = field.name == "nut";
        for (const auto& patch : flow.patches) {
            const bool at_wall = !is_opening(patch);
            const auto value = field.name == "nuTilda" && at_wall ? "0" : start;
            field.sides[patch.word] =
                at_wall       ? with_start(row.wall, value)
                : found_later ? with_start({{"type", "calculated"}}, "0")
                              : with_start({{"type", "inletOutlet"}, {"inletValue", same(start)}}, start);
        }
        all.push_back(std::move(field));
    }
    return all;
}

std::vector<FieldFile> fields_of(const FlowCase& flow) {
    FieldFile velocity{"U", "volVectorField", dimensions(0, 1, -1), same("(0 0 0)")};
    FieldFile pressure{flow.has_heat ? "p_rgh" : "p", "volScalarField", dimensions(0, 2, -2), same("0")};
    for (const auto& patch : flow.patches) {
        velocity.sides[patch.word] = velocity_at(flow, patch);
        pressure.sides[patch.word] = pressure_at(flow, patch);
    }
    std::vector<FieldFile> all{velocity, pressure};
    if (flow.has_heat) {
        FieldFile whole{"p", "volScalarField", dimensions(0, 2, -2), same("0")};
        FieldFile warmth{"T", "volScalarField", dimensions(0, 0, 0, 1), same(number(flow.space.start_K))};
        FieldFile leading{"alphat", "volScalarField", dimensions(0, 2, -1), same("0")};
        for (const auto& patch : flow.patches) {
            const Json found = with_start({{"type", "calculated"}}, "0");
            whole.sides[patch.word] = found;
            warmth.sides[patch.word] = temperature_at(flow, patch);
            leading.sides[patch.word] =
                is_opening(patch) || !flow.space.averaged
                    ? found
                    : with_start({{"type", "alphatJayatillekeWallFunction"}, {"Prt", "0.85"}}, "0");
        }
        all.insert(all.end(), {whole, warmth, leading});
    }
    if (flow.space.averaged) std::ranges::copy(whirl_fields(flow), std::back_inserter(all));
    return all;
}

/// What a condition says in OpenFOAM's words about this field, or null.
Json own_words(const FlowCase& flow, const Patch& patch, const std::string& field) {
    Json found;
    for (const auto& one : flow.conditions) {
        const auto& where = one.where;
        const bool here = std::ranges::find(where, patch.name) != where.end() ||
                          (!patch.part.empty() && std::ranges::find(where, patch.part) != where.end());
        const auto words = one.tools.value("openfoam", Json::object());
        if (here && words.contains(field)) found = words[field];
    }
    return found;
}

Json entries_of(const FlowCase& flow, FieldFile field) {
    Json sides = Json::object();
    for (const auto& patch : flow.patches) {
        auto& side = field.sides[patch.word];
        if (patch.kind == "symmetry") side = {{"type", "symmetry"}};
        const auto own = own_words(flow, patch, field.name);
        // Another type brings its own entries, so the old ones would only confuse
        if (own.is_object() && own.contains("type") && own["type"] != side["type"]) side = Json::object();
        if (own.is_object()) lay_over(side, own);
        sides[patch.word] = side;
    }
    return {{"dimensions", field.dimensions}, {"internalField", field.start}, {"boundaryField", sides}};
}

// ---- The mesh ----

/// The box, in even cells. Its sides have the names of the study.
Json block_mesh(const FlowCase& flow) {
    const auto& [low, high] = flow.box;
    std::string corners = "(", counts = "(";
    for (int n = 0; n < 8; ++n) {
        const bool far_x = n % 4 == 1 || n % 4 == 2, far_y = n % 4 >= 2, far_z = n >= 4;
        corners +=
            vector({far_x ? high[0] : low[0], far_y ? high[1] : low[1], far_z ? high[2] : low[2]}) + " ";
    }
    for (std::size_t axis = 0; axis < 3; ++axis) {
        counts += std::format("{} ", std::max(1L, std::lround((high[axis] - low[axis]) / flow.space.size_m)));
    }
    constexpr std::array<std::array<const char*, 2>, 3> faces{
        {{"(0 4 7 3)", "(1 2 6 5)"}, {"(0 1 5 4)", "(3 7 6 2)"}, {"(0 3 2 1)", "(4 5 6 7)"}}};
    std::string sides = "(";
    for (const auto& patch : flow.patches) {
        if (patch.kind == "part") continue;
        std::size_t axis = flow.space.axis, end = (patch.name == validation::kOutlet) != flow.space.backwards;
        if (patch.name != validation::kInlet && patch.name != validation::kOutlet) {
            axis = static_cast<std::size_t>(patch.name[0] - 'x');
            end = patch.name.ends_with("high") ? 1 : 0;
        }
        const auto type = is_opening(patch) ? "patch" : patch.kind == "symmetry" ? "symmetry" : "wall";
        sides += std::format("\n    {} {{ type {}; faces ({}); }}", patch.word, type, faces[axis][end]);
    }
    return {{"scale", "1"},
            {"vertices", corners + ")"},
            {"blocks", std::format("(hex (0 1 2 3 4 5 6 7) {}) simpleGrading (1 1 1))", counts)},
            {"edges", "()"},
            {"boundary", sides + ")"}};
}

/// Where a line along `axis` through `from` passes the skins.
std::vector<double> crossings(const std::vector<Skin>& skins, const Point& from, std::size_t axis) {
    const std::size_t a = (axis + 1) % 3, b = (axis + 2) % 3;
    std::vector<double> all;
    for (const auto& skin : skins) {
        for (const auto& triangle : skin.surface.triangles) {
            std::array<Point, 3> p;
            for (std::size_t n = 0; n < 3; ++n) {
                p[n] = skin.surface.points[static_cast<std::size_t>(triangle[n])] - from;
            }
            const auto area = [&](const Point& u, const Point& v) { return u[a] * v[b] - u[b] * v[a]; };
            const double w0 = area(p[1], p[2]), w1 = area(p[2], p[0]), w2 = area(p[0], p[1]);
            const bool inside = (w0 > 0) == (w1 > 0) && (w1 > 0) == (w2 > 0) && w0 + w1 + w2 != 0.0;
            if (inside) {
                all.push_back(from[axis] +
                              (w0 * p[0][axis] + w1 * p[1][axis] + w2 * p[2][axis]) / (w0 + w1 + w2));
            }
        }
    }
    std::ranges::sort(all);
    return all;
}

/// A place in the fluid, which tells the mesher which side of the skin to fill.
std::optional<Point> place_in_fluid(const FlowCase& flow) {
    Point place;
    const auto& [low, high] = flow.box;
    const double cell = flow.space.size_m / std::pow(2.0, flow.space.finer_at_parts);
    for (std::size_t axis = 0; axis < 3; ++axis) place[axis] = low[axis] + 0.37 * cell;
    if (!flow.space.inside) return place;
    // The middle of the widest inner stretch, on a few lines across the middle of the space
    const std::size_t across = (flow.space.axis + 1) % 3, up = (flow.space.axis + 2) % 3;
    double widest = 0.0;
    std::optional<Point> best;
    for (int n = 1; n < 32; ++n) {
        Point from;
        from[flow.space.axis] = 0.5 * (low[flow.space.axis] + high[flow.space.axis]) + 0.013 * cell;
        from[up] = std::lerp(low[up], high[up], n / 32.0 + 1e-4);
        const auto walls = crossings(flow.skins, from, across);
        for (std::size_t k = 0; k + 1 < walls.size() && walls.size() % 2 == 0; k += 2) {
            if (walls[k + 1] - walls[k] <= widest) continue;
            widest = walls[k + 1] - walls[k];
            from[across] = 0.5 * (walls[k] + walls[k + 1]);
            best = from;
        }
    }
    return best;
}

Json snappy_mesh(const FlowCase& flow, const Point& place) {
    const int level = flow.space.finer_at_parts;
    Json shapes = Json::object(), levels = Json::object(), layers = Json::object();
    for (const auto& patch : flow.patches) {
        if (patch.kind != "part") continue;
        shapes[patch.word] = {{"type", "triSurfaceMesh"}, {"file", std::format("\"{}.stl\"", patch.word)}};
        levels[patch.word] = {{"level", std::format("({0} {0})", level)}, {"patchInfo", {{"type", "wall"}}}};
        layers[patch.word] = {{"nSurfaceLayers", flow.space.layers}};
    }
    return {
        {"castellatedMesh", "true"},
        {"snap", "true"},
        {"addLayers", flow.space.layers > 0 ? "true" : "false"},
        {"geometry", shapes},
        {"castellatedMeshControls",
         {{"maxLocalCells", 10000000},
          {"maxGlobalCells", 20000000},
          {"minRefinementCells", 0},
          {"nCellsBetweenLevels", 2},
          {"features", "()"},
          {"refinementSurfaces", levels},
          {"resolveFeatureAngle", 30},
          {"refinementRegions", Json::object()},
          {"locationInMesh", vector(place)},
          {"allowFreeStandingZoneFaces", "true"}}},
        {"snapControls", {{"nSmoothPatch", 3}, {"tolerance", 2.0}, {"nSolveIter", 30}, {"nRelaxIter", 5}}},
        {"addLayersControls",
         {{"relativeSizes", "true"},
          {"layers", layers},
          {"expansionRatio", 1.2},
          {"finalLayerThickness", 0.4},
          {"minThickness", 0.1},
          {"nGrow", 0},
          {"featureAngle", 130},
          {"nRelaxIter", 3},
          {"nSmoothSurfaceNormals", 1},
          {"nSmoothNormals", 3},
          {"nSmoothThickness", 10},
          {"maxFaceThicknessRatio", 0.5},
          {"maxThicknessToMedialRatio", 0.3},
          {"minMedialAxisAngle", 90},
          {"nBufferCellsNoExtrude", 0},
          {"nLayerIter", 50}}},
        {"meshQualityControls",
         {{"#includeEtc", "\"caseDicts/meshQualityDict\""}, {"nSmoothScale", 4}, {"errorReduction", 0.75}}},
        {"mergeTolerance", "1e-6"}};
}

// ---- Settings of the solver ----

Json schemes_of(const FlowCase& flow) {
    const std::string bounded = flow.steady ? "bounded " : "";
    return {{"ddtSchemes", {{"default", flow.steady ? "steadyState" : "Euler"}}},
            {"gradSchemes", {{"default", "cellLimited Gauss linear 1"}}},
            {"divSchemes",
             {{"default", "Gauss linear"},
              {"\"div\\(phi,.*\\)\"", bounded + "Gauss limitedLinear 1"},
              {"div(phi,U)", bounded + "Gauss linearUpwind grad(U)"}}},
            {"laplacianSchemes", {{"default", "Gauss linear limited 0.5"}}},
            {"interpolationSchemes", {{"default", "linear"}}},
            {"snGradSchemes", {{"default", "limited 0.5"}}},
            {"wallDist", {{"method", "meshWave"}}}};
}

Json solution_of(const FlowCase& flow) {
    Json pressure{{"solver", "GAMG"}, {"smoother", "GaussSeidel"}, {"tolerance", "1e-7"}, {"relTol", "0.01"}};
    Json others{
        {"solver", "PBiCGStab"}, {"preconditioner", "DILU"}, {"tolerance", "1e-8"}, {"relTol", "0.01"}};
    Json last{{"relTol", "0"}};
    Json all{{"solvers",
              {{"\"(p|p_rgh)\"", pressure},
               {"\"(p|p_rgh)Final\"", pressure},
               {"\"(U|T|k|omega|epsilon|nuTilda|R|f|v2|ReThetat|gammaInt|kt|kl).*\"", others}}}};
    all["solvers"]["\"(p|p_rgh)Final\""]["relTol"] = "0";
    if (!flow.steady) {
        all["PIMPLE"] = {{"nOuterCorrectors", 1},
                         {"nCorrectors", 2},
                         {"nNonOrthogonalCorrectors", 1},
                         {"pRefCell", 0},
                         {"pRefValue", 0}};
        return all;
    }
    all["SIMPLE"] = {
        {"nNonOrthogonalCorrectors", 1},
        {"consistent", "yes"},
        {"pRefCell", 0},
        {"pRefValue", 0},
        {"residualControl", {{"\"(p|p_rgh)\"", "1e-4"}, {"\"(U|T|k|omega|epsilon|nuTilda)\"", "1e-5"}}}};
    all["relaxationFactors"] = {{"fields", {{"p_rgh", "0.7"}, {"p", "0.7"}}},
                                {"equations", {{"U", "0.8"}, {"\".*\"", "0.8"}}}};
    return all;
}

Json transport_of(const FlowCase& flow) {
    const double viscosity = flow.value("viscosity") / flow.value("density");
    Json all{{"transportModel", "Newtonian"}, {"nu", number(viscosity)}};
    if (flow.has_heat) {
        all["beta"] = number(flow.value("thermal_expansion"));
        all["TRef"] = number(flow.space.start_K);
        all["Pr"] =
            number(flow.value("viscosity") * flow.value("heat_capacity") / flow.value("conductivity"));
        all["Prt"] = "0.85";
    }
    lay_over(all, flow.own_fluid);
    return all;
}

Json turbulence_of(const FlowCase& flow) {
    if (!flow.space.averaged) return {{"simulationType", "laminar"}};
    return {{"simulationType", "RAS"}, {"RAS", {{"RASModel", "kOmegaSST"}, {"turbulence", "on"}}}};
}

/// Forces on each part at each step, for a table.
Json functions_of(const FlowCase& flow) {
    Json all = Json::object();
    for (const auto& patch : flow.patches) {
        if (patch.kind != "part") continue;
        const auto& [low, high] = flow.box;
        const Point middle{{(low[0] + high[0]) / 2, (low[1] + high[1]) / 2, (low[2] + high[2]) / 2}};
        all["force_" + patch.word] = {{"type", "forces"},
                                      {"libs", "(forces)"},
                                      {"patches", "(" + patch.word + ")"},
                                      {"rho", "rhoInf"},
                                      {"rhoInf", number(flow.value("density"))},
                                      {"CofR", vector(middle)}};
    }
    lay_over(all, flow.own_outputs);
    return all;
}

/// Puts the words of the user over our files.
class CaseFolder {
  public:
    CaseFolder(fs::path folder, const Json& own) : folder_(std::move(folder)), own_(own) {}

    void add(const std::string& name, Json entries, const std::string& kind = "dictionary") {
        if (own_.contains(name) && own_[name].is_string()) {
            files_[name] = own_[name];
            return;
        }
        if (own_.contains(name)) lay_over(entries, own_[name]);
        files_[name] = write_file(fs::path(name).filename().string(), kind, entries);
    }
    void add_text(const std::string& name, std::string text) { files_[name] = std::move(text); }

    Outcome<std::vector<std::string>> write() {
        for (const auto& [name, value] : own_.items()) {
            if (name.find('/') == std::string::npos || files_.contains(name)) continue;
            const auto path = fs::path(name).lexically_normal();
            const auto first = path.begin()->string();
            if (first != "system" && first != "constant" && first != "0") {
                return Problem{"E-INPUT", std::format("\"{}\" is not a file of a case", name),
                               "Use a name that starts with system/, constant/, or 0/"};
            }
            files_[name] = value.is_string() ? value.get<std::string>()
                                             : write_file(path.filename().string(), "dictionary", value);
        }
        std::vector<std::string> names;
        for (const auto& [name, text] : files_) {
            const auto path = folder_ / kCaseFolder / name;
            std::error_code failed;
            fs::create_directories(path.parent_path(), failed);
            if (fs::exists(path)) {
                return Problem{"E-INPUT", std::format("{} is there already", path.string()),
                               "Choose a new folder"};
            }
            if (const auto done = files::write_safely(path, text); !done) return done.problem();
            names.push_back((fs::path(kCaseFolder) / name).string());
        }
        return names;
    }

  private:
    fs::path folder_;
    const Json& own_;
    std::map<std::string, std::string> files_{};
};

/// One STL for each part, in text, because its name must be the word of the patch.
std::string stl_of(const std::string& name, const geometry::Surface& surface) {
    std::string text = "solid " + name + "\n";
    for (const auto& triangle : surface.triangles) {
        text += "facet normal 0 0 0\nouter loop\n";
        for (const auto corner : triangle) {
            const auto& p = surface.points[static_cast<std::size_t>(corner)];
            text += std::format("vertex {} {} {}\n", p[0], p[1], p[2]);
        }
        text += "endloop\nendfacet\n";
    }
    return text + "endsolid " + name + "\n";
}

}  // namespace

Json control_of(const FlowCase& flow, const Stage& stage) {
    Json all{{"application", flow.application()},
             {"startFrom", "latestTime"},
             {"startTime", 0},
             {"stopAt", "endTime"},
             {"endTime", number(stage.until)},
             {"deltaT", number(flow.steady ? 1.0 : flow.end_s / flow.steps)},
             {"writeControl", flow.steady ? "timeStep" : "adjustableRunTime"},
             {"writeInterval", number(stage.every)},
             {"writeFormat", "ascii"},
             {"writePrecision", 12},
             {"timeFormat", "general"},
             {"timePrecision", 8},
             {"runTimeModifiable", "false"}};
    if (!flow.steady) {
        all["adjustTimeStep"] = "yes";
        all["maxCo"] = 0.9;
        all["maxDeltaT"] = number(flow.end_s / flow.steps);
    }
    all["libs"] = "(atmosphericModels)";  // for a given flow of heat
    all["functions"] = functions_of(flow);
    const std::string file = "system/controlDict";
    if (flow.own.contains(file) && flow.own[file].is_object()) lay_over(all, flow.own[file]);
    return all;
}

Outcome<std::vector<std::string>> write_case_folder(const FlowCase& flow, const fs::path& folder) {
    const auto place = place_in_fluid(flow);
    if (!place) {
        return Problem{"E-SHAPE", "No place inside the part was found for the fluid",
                       "The part must be closed, but for the ends that the inlet and the outlet cut off"};
    }
    CaseFolder files(folder, flow.own);
    files.add("system/blockMeshDict", block_mesh(flow));
    files.add("system/snappyHexMeshDict", snappy_mesh(flow, *place));
    files.add("system/controlDict", control_of(flow, flow.stages.front()));
    files.add("system/fvSchemes", schemes_of(flow));
    files.add("system/fvSolution", solution_of(flow));
    files.add("constant/transportProperties", transport_of(flow));
    files.add("constant/turbulenceProperties", turbulence_of(flow));
    if (flow.has_heat) {
        files.add("constant/g", {{"dimensions", dimensions(0, 1, -2)}, {"value", vector(flow.space.gravity)}},
                  "uniformDimensionedVectorField");
    }
    for (auto& field : fields_of(flow)) {
        const auto kind = field.kind;
        const auto name = "0/" + field.name;
        files.add(name, entries_of(flow, std::move(field)), kind);
    }
    std::size_t n = 0;
    for (const auto& patch : flow.patches) {
        if (patch.kind != "part") continue;
        files.add_text(std::format("constant/triSurface/{}.stl", patch.word),
                       stl_of(patch.word, flow.skins[n++].surface));
    }
    return files.write();
}

}  // namespace matrix::openfoam
