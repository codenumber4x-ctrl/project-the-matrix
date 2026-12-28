// matrix-geometry: one job with a CAD file, then it ends. See client.cpp, which starts it.
//   matrix-geometry read FILE UNIT FINENESS_M      writes answer.json and one .ply for each part here
//   matrix-geometry write SHAPE.ply FILE NAME      writes answer.json here
#include <cstdio>
#include <nlohmann/json.hpp>

#include "adapters/opencascade/cad.hpp"
#include "core/geometry/formats/formats.hpp"

using namespace matrix;
using Json = nlohmann::json;

namespace {

Json row(const Problem& problem) { return {problem.code, problem.text, problem.fix}; }

Json read(const std::string& path, const std::string& unit, const std::string& fineness) {
    geometry::ImportOptions options{.unit = {}, .fineness_m = std::stod(fineness)};
    if (!unit.empty()) {
        const auto known = units::parse_unit(unit);
        if (!known) return {{"problem", row(known.problem())}};
        options.unit = known.value();
    }
    const auto imported = opencascade::read(path, options);
    if (!imported) return {{"problem", row(imported.problem())}};
    Json answer{{"format", imported.value().format}, {"unit", imported.value().unit}};
    answer["warnings"] = Json::array();
    for (const auto& warning : imported.value().warnings) answer["warnings"].push_back(row(warning));
    answer["parts"] = Json::array();
    for (const auto& part : imported.value().parts) {
        const auto file = std::to_string(answer["parts"].size()) + ".ply";
        const auto written = files::write_safely(file, geometry::formats::write_ply(part.surface, ""));
        if (!written) return {{"problem", row(written.problem())}};
        answer["parts"].push_back({{"name", part.name}, {"file", file}});
    }
    return answer;
}

Json write(const std::string& source, const std::string& target, const std::string& name) {
    const auto data = files::read_all(source);
    if (!data) return {{"problem", row(data.problem())}};
    const auto surface = geometry::formats::read_ply(data.value(), source);
    if (!surface) return {{"problem", row(surface.problem())}};
    const auto written = opencascade::write(target, surface.value(), name);
    if (!written) return {{"problem", row(written.problem())}};
    return Json::object();
}

}  // namespace

int main(int count, char** words) {
    const std::vector<std::string> list(words, words + count);
    if (list.size() != 5 || (list[1] != "read" && list[1] != "write")) {
        std::fputs("The Matrix starts this program itself, to read and write CAD files.\n", stderr);
        return 2;
    }
    const auto answer =
        list[1] == "read" ? read(list[2], list[3], list[4]) : write(list[2], list[3], list[4]);
    // Names in CAD files may hold broken letters.
    const auto text = answer.dump(-1, ' ', false, Json::error_handler_t::replace);
    return files::write_safely("answer.json", text) ? 0 : 1;
}
