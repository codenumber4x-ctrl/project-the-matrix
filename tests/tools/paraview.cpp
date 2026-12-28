// ParaView without its window. Shapes: BodyParts3D, read from the anatomy folder.
#include <algorithm>
#include <catch2/catch_approx.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <cstring>
#include <fstream>

#include "adapters/catalogue/catalogue.hpp"
#include "adapters/paraview/filters.hpp"
#include "core/results/reader.hpp"
#include "tests/own_folders.hpp"
#include "tests/small_run.hpp"

namespace fs = std::filesystem;
using namespace matrix;
using Catch::Matchers::ContainsSubstring;

namespace {

/// The femur with a field that is its height
struct Sample {
    files::ScratchFolder folder;
    fs::path file = folder.path() / "bone.vtu";
    double low = 1e9, high = -1e9;
    Sample() {
        const auto& mesh = tests::small_femur();
        std::vector<double> height, still(3 * mesh.points.size(), 0.0);
        for (const auto& p : mesh.points) height.push_back(p[2]);
        std::tie(low, high) = std::pair(*std::ranges::min_element(height), *std::ranges::max_element(height));
        REQUIRE(geometry::write_vtu(file, mesh,
                                    {{"height (m)", true, 1, height}, {"movement (m)", true, 3, still}}));
    }
};
const Sample& sample() {
    static const Sample one;
    return one;
}

Result value(Outcome<Result> outcome) {
    if (!outcome) FAIL(outcome.problem().code << ": " << outcome.problem().text);
    return std::move(outcome.value());
}

Outcome<Result> call(const std::string& function, const Json& values, const std::string& source,
                     const std::string& target) {
    const tests::OwnFolders own;
    static const auto known = adapters::catalogue_of(*paraview::make_adapter());
    REQUIRE(known);
    const auto feature = adapters::find_feature(*known.value(), function);
    REQUIRE(feature);
    Progress nobody;
    return paraview::make_adapter()->call(
        {.function = feature.value()["name"], .values = values, .source = source, .target = target},
        feature.value(), nobody);
}

/// Width and height from the head of a PNG file
std::array<unsigned, 2> size_of(const std::string& png) {
    const auto number = [&](std::size_t at) {
        unsigned all = 0;
        for (std::size_t i = 0; i < 4; ++i) all = all * 256 + static_cast<unsigned char>(png[at + i]);
        return all;
    };
    return {number(16), number(20)};
}

}  // namespace

TEST_CASE("every group of ParaView is in its list", "[paraview][catalogue]") {
    const tests::OwnFolders own;
    const auto known = adapters::catalogue_of(*paraview::make_adapter());
    if (!known) FAIL(known.problem().text);
    std::map<std::string, int> groups;
    for (const auto& feature : known.value()->features) ++groups[feature["group"]];
    CHECK_THAT(known.value()->version, ContainsSubstring("6.2.1"));
    CHECK(groups["sources"] > 200);
    CHECK(groups["filters"] > 250);
    CHECK(groups["writers"] > 40);
    CHECK(adapters::find_setting(*known.value(), "Slice.SliceType"));
    CHECK_FALSE(adapters::find_feature(*known.value(), "ProgrammableFilter").value()["asks"].empty());
}

TEST_CASE("part of TST-ADP-115: ParaView reads the values of our results", "[paraview]") {
    Progress nobody;
    const auto facts = value(paraview::look(sample().file.string(), nobody)).value;
    CHECK(facts["points"] == tests::small_femur().points.size());
    CHECK(facts["elements"] == tests::small_femur().tets.size());
    const auto field = std::ranges::find(facts["fields"], "height (m)",
                                         [](const Json& one) { return one["name"].get<std::string>(); });
    REQUIRE(field != facts["fields"].end());
    CHECK((*field)["smallest"] == sample().low);
    CHECK((*field)["largest"] == sample().high);

    CHECK(paraview::look((sample().folder.path() / "none.vtu").string(), nobody).problem().code ==
          "E-NOTFOUND");
    const auto broken = sample().folder.path() / "broken.vtu";
    REQUIRE(files::write_safely(broken, "nothing"));
    CHECK_FALSE(paraview::look(broken.string(), nobody));
}

TEST_CASE("a filter is called by its own name and settings", "[paraview]") {
    const auto target = sample().folder.path() / "half.vtu";
    const double middle = 0.5 * (sample().low + sample().high);
    const auto answer = value(call("Threshold",
                                   {{"Scalars", {"POINTS", "height (m)"}},
                                    {"LowerThreshold", middle},
                                    {"UpperThreshold", 10.0},
                                    {"AllScalars", 1}},
                                   sample().file.string(), target.string()));
    // The same, counted by ourselves
    const auto& mesh = tests::small_femur();
    const auto expected = std::ranges::count_if(mesh.tets, [&](const auto& tet) {
        return std::ranges::all_of(
            tet, [&](auto corner) { return mesh.points[static_cast<std::size_t>(corner)][2] >= middle; });
    });
    CHECK(answer.value["elements"] == expected);
    CHECK(fs::exists(target));

    CHECK_THAT(call("Threshold", {{"LowerTreshold", 1}}, sample().file.string(), "").problem().fix,
               ContainsSubstring("LowerThreshold"));
    CHECK(call("Threshold", Json::object(), "", "").problem().code == "E-INPUT");
    CHECK(call("XMLUnstructuredGridWriter", Json::object(), sample().file.string(), "").problem().code ==
          "E-INPUT");
}

TEST_CASE("a result goes to other formats with the same points and values", "[paraview]") {
    Progress nobody;
    for (const auto* ending : {".vtkhdf", ".vtk", ".pvd"}) {
        const auto target = (sample().folder.path() / "bone").string() + ending;
        value(paraview::export_file(sample().file.string(), target, Json::object(), nobody));
        const auto facts = value(paraview::look(target, nobody)).value;
        INFO(ending);
        CHECK(facts["points"] == tests::small_femur().points.size());
        const auto field = std::ranges::find(facts["fields"], "height (m)",
                                             [](const Json& one) { return one["name"].get<std::string>(); });
        REQUIRE(field != facts["fields"].end());
        CHECK((*field)["largest"].get<double>() == Catch::Approx(sample().high));
    }
    for (const auto* ending : {".stl", ".gltf", ".x3d", ".csv", ".ply", ".obj"}) {
        const auto target = (sample().folder.path() / "bone").string() + ending;
        value(paraview::export_file(sample().file.string(), target, Json::object(), nobody));
        INFO(ending);
        CHECK(fs::file_size(target) > 1000);
    }
    const auto unknown = paraview::export_file(
        sample().file.string(), (sample().folder.path() / "bone.foo").string(), Json::object(), nobody);
    CHECK(unknown.problem().code == "E-EXPORT");
    CHECK(paraview::export_file(sample().file.string(), (sample().folder.path() / "bone").string(),
                                Json::object(), nobody)
              .problem()
              .code == "E-INPUT");
    CHECK(paraview::export_file(sample().file.string(), (sample().folder.path() / "no/bone.vtk").string(),
                                Json::object(), nobody)
              .problem()
              .code == "E-NOTFOUND");
}

TEST_CASE("a picture has the wanted size, background, and run", "[paraview]") {
    Progress nobody;
    paraview::Picture picture;
    picture.source = sample().file.string();
    picture.target = (sample().folder.path() / "light.png").string();
    picture.field = "height";
    picture.size = {320, 240};
    picture.run = "run-7";
    picture.state = (sample().folder.path() / "scene.pvsm").string();
    value(paraview::save_picture(picture, nobody));
    const auto light = files::read_all(picture.target).value();
    CHECK(size_of(light) == std::array<unsigned, 2>{320, 240});
    CHECK(light.find(std::string("tEXtrun\0run-7", 13)) != std::string::npos);
    CHECK(fs::file_size(picture.state) > 1000);

    picture.target = (sample().folder.path() / "dark.bmp").string();
    picture.state.clear();
    picture.dark = true;
    value(paraview::save_picture(picture, nobody));
    const auto dark = files::read_all(picture.target).value();
    CHECK(static_cast<unsigned char>(dark.back()) < 90);  // the last corner shows the background

    picture.field = "hight";
    CHECK_THAT(paraview::save_picture(picture, nobody).problem().fix, ContainsSubstring("height"));
    picture.field = "height";
    picture.size = {0, 5};
    CHECK(paraview::save_picture(picture, nobody).problem().code == "E-INPUT");
}

TEST_CASE("the scale bar of a picture is as long as it says", "[paraview]") {
    Progress nobody;
    paraview::Picture picture;
    picture.source = sample().file.string();
    picture.target = (sample().folder.path() / "scale.bmp").string();
    picture.size = {600, 800};
    picture.dark = true;
    const auto answer = value(paraview::save_picture(picture, nobody)).value;
    const auto bmp = files::read_all(picture.target).value();
    constexpr std::size_t kWidth = 600, kHeight = 800, kHead = 54, kRow = kWidth * 3;
    REQUIRE(bmp.size() == kHead + kRow * kHeight);
    // Rows go from the bottom to the top. The background has no colour as bright as this.
    const auto shines = [&](std::size_t row, std::size_t column) {
        return static_cast<unsigned char>(bmp[kHead + row * kRow + column * 3 + 1]) > 60;
    };
    long bar = 0, lowest = -1, highest = -1;
    for (std::size_t row = 0; row < kHeight; ++row) {
        long run = 0;
        for (std::size_t column = kWidth / 4; column < kWidth * 3 / 4; ++column) {
            run = shines(row, column) ? run + 1 : 0;
            if (row < kHeight * 7 / 100) {
                bar = std::max(bar, run);
            } else if (run > 0) {
                if (lowest < 0) lowest = static_cast<long>(row);
                highest = static_cast<long>(row);
            }
        }
    }
    // The bone itself, whose height is known, shows how many dots a metre has.
    const double dots_per_m = static_cast<double>(highest - lowest + 1) / (sample().high - sample().low);
    CHECK_THAT(static_cast<double>(bar),
               Catch::Matchers::WithinAbs(answer["scale_bar_m"].get<double>() * dots_per_m, 3.0));
}

TEST_CASE("a computer that cannot draw is told what to install", "[paraview]") {
    const tests::OwnFolders own;
    ::setenv("__EGL_VENDOR_LIBRARY_FILENAMES", "/no/such", 1);
    paraview::Picture picture;
    picture.source = sample().file.string();
    picture.target = (sample().folder.path() / "never.png").string();
    Progress nobody;
    const auto answer = paraview::save_picture(picture, nobody);
    ::unsetenv("__EGL_VENDOR_LIBRARY_FILENAMES");
    REQUIRE(!answer);
    CHECK(answer.problem().code == "E-MISSING");
    CHECK_THAT(answer.problem().fix, ContainsSubstring("libegl-mesa0"));
}
