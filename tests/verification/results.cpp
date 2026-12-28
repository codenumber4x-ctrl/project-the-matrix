// Reading a finished run, against the solver's own files. Shapes: BodyParts3D, read from the anatomy folder.
#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>

#include "core/files/scratch.hpp"
#include "core/results/compare.hpp"
#include "core/results/reader.hpp"
#include "tests/small_run.hpp"

namespace {

namespace fs = std::filesystem;
using namespace matrix;
using results::Run;

const fs::path& run_folder() {
    static const files::ScratchFolder folder;
    static const fs::path run = [] {
        tests::small_run(folder.path() / "run-1", 700.0);
        return folder.path() / "run-1";
    }();
    return run;
}
Run opened(const fs::path& path = run_folder()) {
    auto run = Run::open(path);
    if (!run) FAIL(run.problem().text);
    return std::move(run.value());
}
results::Field field_of(const Run& run, const std::string& name, const std::string& part = "") {
    const auto field = run.field(name);
    REQUIRE(field);
    const auto numbers = results::one_part(field.value(), part);
    REQUIRE(numbers);
    return numbers.value();
}

/// Rows of FEBio's own text file, without their numbers
std::vector<std::vector<double>> own_file(const fs::path& path) {
    std::ifstream in(path);
    std::vector<std::vector<double>> rows;
    for (std::string line; std::getline(in, line);) {
        if (line.starts_with('*')) continue;
        std::istringstream words(line);
        std::string word;
        std::getline(words, word, ',');
        rows.emplace_back();
        while (std::getline(words, word, ',')) rows.back().push_back(std::stod(word));
    }
    return rows;
}

}  // namespace

TEST_CASE("TST-VIS-101 values are those of the solver's own files", "[febio][results]") {
    const auto run = opened();
    const auto stress = run.field("stress"), movement = run.field("movement (m)");
    REQUIRE(stress);
    REQUIRE(movement);
    CHECK(stress.value().info.unit == "Pa");
    CHECK(movement.value().info.unit == "m");
    const auto elements = own_file(run_folder() / "elements.txt"),
               points = own_file(run_folder() / "points.txt");
    REQUIRE(elements.size() == run.elements().size());
    REQUIRE(points.size() == run.points().size());
    double worst = 0.0;
    for (std::size_t i = 0; i < elements.size(); ++i) {
        for (std::size_t j = 0; j < 6; ++j)
            worst = std::max(worst, std::abs(stress.value().values[6 * i + j] - elements[i][j]));
    }
    for (std::size_t i = 0; i < points.size(); ++i) {
        for (std::size_t j = 0; j < 3; ++j)
            worst = std::max(worst, std::abs(movement.value().values[3 * i + j] - points[i][j]));
    }
    CHECK(worst == 0.0);

    // The same at one place: inside of an element for stress, and at a point for movement
    const std::size_t some = elements.size() / 2;
    const auto inside = results::value_at(run, stress.value(), run.places(false)[some]);
    REQUIRE(inside);
    CHECK(inside.value() == std::vector(elements[some].begin(), elements[some].begin() + 6));
    const auto corner = results::value_at(run, movement.value(), run.points()[7]);
    REQUIRE(corner);
    for (std::size_t j = 0; j < 3; ++j)
        CHECK(std::abs(corner.value()[j] - points[7][j]) < 1e-9 * std::abs(points[7][j]) + 1e-15);
    const auto outside = results::value_at(run, stress.value(), {10.0, 0.0, 0.0});
    REQUIRE_FALSE(outside);
    CHECK(outside.problem().code == "E-INPUT");
}

// A run holds only its last moment so far, so the part about time is missing.
TEST_CASE("part of TST-VIS-102: a linear field is a straight line", "[results]") {
    const files::ScratchFolder folder;
    const auto& mesh = tests::small_femur();
    const geometry::Point slope{3.0, -2.0, 5.0};
    std::vector<double> values;
    for (const auto& p : mesh.points) values.push_back(1.0 + dot(slope, p));
    REQUIRE(geometry::write_vtu(folder.path() / "line.vtu", mesh, {{"height", true, 1, values}}).ok());
    const auto run = opened(folder.path() / "line.vtu");
    const auto from = run.places(false).front(), to = run.places(false).back();
    const auto line = results::along_line(run, field_of(run, "height"), from, to, 101);
    REQUIRE(line.size() == 101);
    std::size_t inside = 0;
    for (const auto& one : line) {
        if (!one.values) continue;
        ++inside;
        CHECK(std::abs(one.values->front() - (1.0 + dot(slope, one.place))) < 1e-6);
    }
    CHECK(inside >= 2);  // both ends lie in an element, and the bone is bent between them
    CHECK(line.back().distance_m == geometry::length(to - from));
}

TEST_CASE("the largest values are found with their places", "[febio][results]") {
    const auto run = opened();
    const auto mises = field_of(run, "von Mises stress");
    auto sorted = mises.values;
    std::ranges::sort(sorted, std::greater());
    const double limit = 0.5 * (sorted[4] + sorted[5]);
    const auto found = results::find_values(run, mises, {.above = limit, .below = {}, .largest = 3});
    CHECK(found.total == 5);
    REQUIRE(found.places.size() == 3);
    for (std::size_t i = 0; i < 3; ++i) CHECK(found.places[i].value == sorted[i]);
    const auto top = results::extreme(run, mises, true);
    CHECK(top.number == found.places[0].number);
    CHECK(top.place == run.places(false)[top.number]);
    // Elements that are held on all sides have no stress at all, and some meshes have one or more of them.
    const auto smallest = std::ranges::count(sorted, sorted.back());
    const double next = sorted[sorted.size() - static_cast<std::size_t>(smallest) - 1];
    const auto low = results::find_values(run, mises, {.above = {}, .below = next, .largest = 9});
    CHECK(low.total == static_cast<std::size_t>(smallest));
    REQUIRE_FALSE(low.places.empty());
    CHECK(low.places[0].value == sorted.back());

    const auto size = field_of(run, "movement"), z = field_of(run, "movement", "z");
    CHECK(size.values[3] >= std::abs(z.values[3]));
    const auto stress = run.field("stress");
    CHECK(results::one_part(stress.value(), "").problem().code == "E-INPUT");
    CHECK(results::one_part(stress.value(), "xx").value().values[1] == stress.value().values[6]);
    CHECK(run.field("stres").problem().text.ends_with("Did you mean \"stress\"?"));
}

TEST_CASE("a table holds every value with its unit and the run", "[febio][results]") {
    const files::ScratchFolder folder;
    const auto run = opened();
    REQUIRE(results::write_csv(folder.path() / "m.csv", run, {run.field("movement").value()}));
    std::ifstream in(folder.path() / "m.csv");
    std::string line;
    std::getline(in, line);
    CHECK(line.starts_with("# run run-1,"));
    std::getline(in, line);
    CHECK(line == "point,x (m),y (m),z (m),movement x (m),movement y (m),movement z (m)");
    const auto movement = run.field("movement").value();
    std::size_t rows = 0;
    for (; std::getline(in, line); ++rows) {
        const double last = std::stod(line.substr(line.rfind(',') + 1));
        REQUIRE(last == movement.values[3 * rows + 2]);
    }
    CHECK(rows == run.points().size());
    CHECK(results::write_csv(folder.path() / "n.csv", run, {movement, run.field("stress").value()})
              .problem()
              .code == "E-INPUT");
}

TEST_CASE("TST-VIS-106 only the changed setting is listed", "[febio][results]") {
    const files::ScratchFolder folder;
    tests::small_run(folder.path() / "run-2", 350.0);
    const auto one = opened(), other = opened(folder.path() / "run-2");
    const auto answer = results::compare_runs(one, other);
    REQUIRE(answer);
    const auto& settings = answer.value()["settings"];
    REQUIRE(settings.size() == 1);
    CHECK(settings[0]["name"] == "steps[0].load");
    CHECK(settings[0]["first"] == "700 N");
    CHECK(settings[0]["second"] == "350 N");
    CHECK(answer.value()["versions"].empty());
    CHECK(answer.value()["same_mesh"] == true);
    // Half the load gives nearly half the movement, because the bone hardly bends.
    const auto& movement = answer.value()["fields"][0];
    CHECK(movement["name"] == "movement");
    CHECK(std::abs(movement["share_of_largest_value"].get<double>() - 0.5) < 0.01);
    CHECK(results::compare_runs(one, one).value()["settings"].empty());
}

TEST_CASE("a check of a result notices damage", "[febio][results]") {
    CHECK(results::check_run(opened())["passed"] == true);

    const files::ScratchFolder folder;
    const auto& mesh = tests::small_femur();
    std::vector<double> ratio(mesh.tets.size(), 1.0);
    ratio[3] = 0.5;
    REQUIRE(
        geometry::write_vtu(folder.path() / "result.vtu", mesh, {{"volume ratio", false, 1, ratio}}).ok());
    REQUIRE(
        files::write_safely(
            folder.path() / "summary.json",
            R"({"balance":{"passed":false,"force_left_over":0.2,"limit":1e-6},"outputs_sha256":{"result.vtu":"0"}})")
            .ok());
    const auto told = results::check_run(opened(folder.path()));
    CHECK(told["passed"] == false);
    std::map<std::string, Json> checks;
    for (const auto& one : told["checks"]) checks[one["name"]] = one["passed"];
    CHECK(checks == std::map<std::string, Json>{
                        {"numbers", true}, {"files", false}, {"force balance", false}, {"volume", false}});
}

TEST_CASE("a damaged or foreign file is refused", "[results]") {
    const files::ScratchFolder folder;
    const auto file = folder.path() / "result.vtu";
    const auto whole = files::read_all(run_folder() / "result.vtu").value();
    for (const double share : {0.0, 0.001, 0.02, 0.5, 0.999}) {
        REQUIRE(files::write_safely(file, whole.substr(0, static_cast<std::size_t>(
                                                              share * static_cast<double>(whole.size()))))
                    .ok());
        const auto run = Run::open(folder.path());
        REQUIRE_FALSE(run);
        CHECK((run.problem().code == "E-RESULT" || run.problem().code == "E-READ"));
    }
    fs::remove(file);
    CHECK(Run::open(folder.path()).problem().code == "E-RESULT");
    CHECK(Run::open(folder.path() / "none").problem().code == "E-READ");
}
