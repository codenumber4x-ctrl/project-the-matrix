#include <algorithm>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <random>
#include <set>

#include "core/files/scratch.hpp"
#include "core/geometry/export/export.hpp"
#include "core/geometry/mesh/quality.hpp"
#include "core/geometry/mesh/store.hpp"
#include "core/geometry/repair/find.hpp"
#include "tests/mesh_of.hpp"

using namespace matrix;
using Catch::Matchers::ContainsSubstring;
using geometry::Mesh;
using geometry::Region;

namespace {

units::Unit unit(std::string_view name) { return units::parse_unit(name).value(); }

double height(const Mesh& mesh, std::int32_t i) { return mesh.points[static_cast<std::size_t>(i)][2]; }

/// A coarse femur with groups of elements, faces, and points, as a study would have them.
const Mesh& bone() {
    static const Mesh mesh = [] {
        auto made = tests::mesh_of(tests::body_part("FJ3365"), 15.0, 1.5);
        const auto skin = geometry::surface_of(made);
        const auto box = geometry::find_problems(skin);
        const double middle = 0.5 * (box.low[2] + box.high[2]), low = 0.9 * box.low[2] + 0.1 * box.high[2];
        Region upper{.name = "upper half", .tets = {}, .faces = {}, .points = {}}, lower = upper,
                                                                                   knee = upper;
        lower.name = "lower, \"half\" & <more> 100%";
        knee.name = "knee";
        for (std::size_t i = 0; i < made.tets.size(); ++i) {
            (height(made, made.tets[i][0]) > middle ? upper : lower)
                .tets.push_back(static_cast<std::int32_t>(i));
        }
        for (const auto& t : skin.triangles) {
            if (std::ranges::all_of(t, [&](auto i) { return height(made, i) < low; }))
                knee.faces.push_back(t);
        }
        for (std::size_t i = 0; i < made.points.size(); ++i) {
            if (made.points[i][2] < low) knee.points.push_back(static_cast<std::int32_t>(i));
        }
        made.regions = {upper, lower, knee};
        return made;
    }();
    return mesh;
}

/// A face with its lowest corner first, so that only its direction counts.
geometry::Triangle turned(geometry::Triangle t) {
    std::ranges::rotate(t, std::ranges::min_element(t));
    return t;
}

/// The members of a region by their corners, because a format may change the order of elements.
struct Members {
    std::set<geometry::Tet> tets;
    std::set<geometry::Triangle> faces;
    std::set<std::int32_t> points;
    bool operator==(const Members&) const = default;
};
std::map<std::string, Members> members_of(const Mesh& mesh) {
    std::map<std::string, Members> all;
    for (const auto& region : mesh.regions) {
        auto& members = all[region.name];
        for (const auto tet : region.tets) members.tets.insert(mesh.tets[static_cast<std::size_t>(tet)]);
        for (const auto& face : region.faces) members.faces.insert(turned(face));
        members.points.insert(region.points.begin(), region.points.end());
    }
    return all;
}

void check_same(const Mesh& again, const Mesh& mesh, double precision_m) {
    REQUIRE(again.points.size() == mesh.points.size());
    REQUIRE(again.tets.size() == mesh.tets.size());
    double farthest = 0.0;
    for (std::size_t i = 0; i < mesh.points.size(); ++i) {
        farthest = std::max(farthest, geometry::length(again.points[i] - mesh.points[i]));
    }
    CHECK(farthest <= precision_m);
    CHECK((std::set(again.tets.begin(), again.tets.end()) == std::set(mesh.tets.begin(), mesh.tets.end())));
    const auto before = geometry::check_quality(mesh), after = geometry::check_quality(again);
    CHECK(after.inverted.empty());
    CHECK(std::abs(after.volume_m3 / before.volume_m3 - 1.0) < 1e-9);
    CHECK((members_of(again) == members_of(mesh)));
}

/// Numbers as VTK writes them inside its files: their size in bytes and themselves, as base64.
template <class T>
std::string base64(const std::vector<T>& values) {
    const auto size = static_cast<std::uint32_t>(values.size() * sizeof(T));
    std::string bytes(reinterpret_cast<const char*>(&size), sizeof size);
    bytes.append(reinterpret_cast<const char*>(values.data()), size);
    constexpr std::string_view letters = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string text;
    for (std::size_t i = 0; i < bytes.size(); i += 3) {
        const auto byte = [&](std::size_t n) {
            return i + n < bytes.size() ? static_cast<unsigned>(static_cast<unsigned char>(bytes[i + n]))
                                        : 0U;
        };
        const unsigned three = byte(0) << 16U | byte(1) << 8U | byte(2);
        for (unsigned n = 0; n < 4; ++n) {
            text += i + n <= bytes.size() ? letters[three >> (18U - 6U * n) & 63U] : '=';
        }
    }
    return text;
}

}  // namespace

// Part of TST-OPEN-103: each format, read back by our own reader.
TEST_CASE("a bone mesh and its regions are the same after each format", "[TST-OPEN-103][export]") {
    REQUIRE(bone().regions[2].faces.size() > 10);
    const files::ScratchFolder folder;
    struct Kind {
        std::string file, version;
    };
    const auto kind = GENERATE(Kind{"a.msh", ""}, Kind{"a.msh", "4.1"}, Kind{"a.vtu", ""}, Kind{"a.vtk", ""},
                               Kind{"a.inp", ""}, Kind{"a.bdf", ""}, Kind{"a.nas", ""}, Kind{"a.feb", ""});
    const std::string in = GENERATE("m", "mm");
    CAPTURE(kind.file, kind.version, in);
    const auto path = folder.path() / kind.file;
    // A quotation mark has no place in the names of Gmsh and Abaqus.
    auto mesh = bone();
    if (kind.file == "a.msh" || kind.file == "a.inp") mesh.regions[1].name = "lower, half & <more> 100%";
    const auto report = geometry::export_mesh(mesh, path, {.unit = unit(in), .version = kind.version});
    REQUIRE(report);
    CHECK(report.value().lost.empty());
    CHECK(report.value().elements == mesh.tets.size());

    const auto again = geometry::read_mesh(path, std::nullopt);
    if (!again) FAIL(again.problem().text);
    // Nastran has 16 letters for a number.
    const bool nastran = kind.file == "a.bdf" || kind.file == "a.nas";
    check_same(again.value(), mesh, nastran ? 1e-11 : 1e-15);
    CHECK(geometry::read_mesh(path, unit("inch")).problem().code == "E-UNIT");
}

TEST_CASE("what a format cannot hold is named", "[export]") {
    const files::ScratchFolder folder;
    auto mesh = bone();
    auto& more = mesh.regions[2].tets;
    more = {0, 1, 2};  // these belong to a half too
    for (const auto* file : {"a.msh", "a.bdf"}) {
        const auto report = geometry::export_mesh(mesh, folder.path() / file, {});
        REQUIRE(report);
        REQUIRE(report.value().lost.size() == 1);
        CHECK_THAT(report.value().lost[0].text,
                   ContainsSubstring("3 elements belong to more than one region"));
    }
    for (const auto& [file, version] :
         {std::pair("b.msh", "4.1"), {"b.vtu", ""}, {"b.vtk", ""}, {"b.feb", ""}, {"b.inp", ""}}) {
        CAPTURE(file);
        auto plain = mesh;
        plain.regions[1].name = "lower half";
        const auto report = geometry::export_mesh(plain, folder.path() / file, {.version = version});
        REQUIRE(report);
        CHECK(report.value().lost.empty());
        const auto again = geometry::read_mesh(folder.path() / file, std::nullopt);
        REQUIRE(again);
        check_same(again.value(), plain, 1e-15);
    }
    const auto skin = geometry::export_mesh(mesh, folder.path() / "a.ply", {});
    REQUIRE(skin);
    CHECK(skin.value().triangles == geometry::surface_of(mesh).triangles.size());
    REQUIRE(skin.value().lost.size() == 1);
    CHECK_THAT(skin.value().lost[0].text, ContainsSubstring("Only the skin"));
    const auto last = static_cast<std::int32_t>(mesh.points.size() - 1);
    mesh.regions[2].faces.push_back({0, last / 2, last});  // not the side of an element
    CHECK_FALSE(geometry::export_mesh(mesh, folder.path() / "a.inp", {}).value().lost.empty());
    CHECK(geometry::export_mesh(mesh, folder.path() / "a.vtu", {.version = "4.1"}).problem().code ==
          "E-INPUT");
}

TEST_CASE("a mesh file that was cut short is refused, or is seen to be smaller", "[import]") {
    const files::ScratchFolder folder;
    const std::string file = GENERATE("a.msh", "a.vtu", "a.vtk", "a.inp", "a.bdf", "a.feb");
    const std::string version = file == "a.msh" ? GENERATE("2.2", "4.1") : "";
    CAPTURE(file, version);
    const auto path = folder.path() / file;
    auto mesh = bone();
    mesh.regions.clear();
    REQUIRE(geometry::export_mesh(mesh, path, {.version = version}));
    const auto data = files::read_all(path).value();
    std::mt19937 random(8);
    for (int i = 0; i < 60; ++i) {
        const auto at = random() % (data.size() - 40);
        CAPTURE(at);
        REQUIRE(files::write_safely(path, data.substr(0, at)));
        const auto cut = geometry::read_mesh(path, unit("m"));
        if (cut) {
            CHECK(file == "a.inp");  // the only format without an end
            CHECK(cut.value().tets.size() < mesh.tets.size());
        } else {
            CHECK((cut.problem().code == "E-READ" || cut.problem().code == "E-UNIT"));
        }
    }
    // One wrong letter somewhere must never do harm. Most of them only change a number.
    for (int i = 0; i < 60; ++i) {
        auto wrong = data;
        wrong[random() % wrong.size()] = static_cast<char>(random() % 256);
        REQUIRE(files::write_safely(path, wrong));
        const auto read = geometry::read_mesh(path, unit("m"));
        if (!read) CHECK_FALSE(read.problem().text.empty());
    }
}

TEST_CASE("elements that no solver of ours can use are named with their count", "[import]") {
    const files::ScratchFolder folder;
    const auto read = [&](const std::string& name, const std::string& text) {
        REQUIRE(files::write_safely(folder.path() / name, text));
        const auto mesh = geometry::read_mesh(folder.path() / name, unit("mm"));
        REQUIRE_FALSE(mesh);
        CHECK(mesh.problem().code == "E-READ");
        return mesh.problem().text;
    };
    // Only the lines about elements matter here, so the points of a real bone are not needed.
    const std::string nodes = "1, 0, 0, 0\n2, 1, 0, 0\n3, 0, 1, 0\n4, 0, 0, 1\n";
    CHECK_THAT(
        read("a.inp", "*Node\n" + nodes + "*Element, type=C3D8R\n7, 1,2,3,4,1,2,3,4\n8, 1,2,3,4,\n1,2,3,4\n"),
        ContainsSubstring("2 elements of type C3D8R"));
    CHECK_THAT(read("b.inp", "*Part, name=a\n*Node\n" + nodes + "*End Part\n*Part, name=b\n*Node\n" + nodes +
                                 "*End Part\n"),
               ContainsSubstring("2 parts"));
    CHECK_THAT(
        read("a.bdf",
             "GRID,1,,0.,0.,0.\nCTETRA,1,1,1,2,3,4,5,6\n,7,8,9,10\nCHEXA,2,1,1,2,3,4,5,6\n,7,8\nENDDATA\n"),
        ContainsSubstring("1 elements of CTETRA with middle points, 1 elements of chexa"));
    CHECK_THAT(read("a.feb",
                    "<febio_spec version=\"4.0\"><Mesh><Nodes><node id=\"1\">0,0,0</node></Nodes>"
                    "<Elements type=\"hex8\" name=\"a\"><elem id=\"1\">1,1,1,1,1,1,1,1</elem></Elements>"
                    "</Mesh></febio_spec>"),
               ContainsSubstring("1 elements of kind hex8"));
    CHECK_THAT(read("a.vtk",
                    "# vtk DataFile Version 3.0\nx\nASCII\nDATASET UNSTRUCTURED_GRID\nPOINTS 1 float\n0 0 0\n"
                    "CELLS 1 9\n8 0 0 0 0 0 0 0 0\nCELL_TYPES 1\n12\n"),
               ContainsSubstring("1 elements of 8 corners"));
}

TEST_CASE("the ways of writing that other programs use are understood", "[import]") {
    const auto& mesh = bone();
    const files::ScratchFolder folder;
    std::string text;
    std::string name;
    SECTION("Abaqus: sets by range and by name, capitals, and parts of a study") {
        name = "a.inp";
        text = "*HEADING\nbone\n*NODE, NSET=ALL\n";
        for (std::size_t i = 0; i < mesh.points.size(); ++i) {
            const auto& p = mesh.points[i];
            text += std::format("  {},  {:.17E}, {:.17E}, {:.17E}\r\n", 10 * i + 10, p[0], p[1], p[2]);
        }
        text += "*ELEMENT, TYPE=C3D4, ELSET=BONE\n";
        for (std::size_t i = 0; i < mesh.tets.size(); ++i) {
            const auto& t = mesh.tets[i];
            text += std::format("{},{},{},{},{}\n", i + 1, 10 * t[0] + 10, 10 * t[1] + 10, 10 * t[2] + 10,
                                10 * t[3] + 10);
        }
        text +=
            "*ELSET, ELSET=First, GENERATE\n1, 9, 2\n*ELSET, ELSET=BOTH\nfirst, 2\n*MATERIAL, "
            "NAME=x\n*ELASTIC\n1., 0.3\n";
        REQUIRE(files::write_safely(folder.path() / name, text));
        const auto read = geometry::read_mesh(folder.path() / name, unit("m"));
        if (!read) FAIL(read.problem().text);
        CHECK((read.value().tets == mesh.tets));
        CHECK((read.value().points == mesh.points));
        const auto groups = members_of(read.value());
        CHECK(groups.at("BONE").tets.size() == mesh.tets.size());
        CHECK(groups.at("ALL").points.size() == mesh.points.size());
        CHECK(groups.at("First").tets.size() == 5);
        CHECK(groups.at("BOTH").tets.size() == 6);
    }
    SECTION("Nastran: short numbers in narrow fields") {
        name = "a.bdf";
        text = "SOL 101\nCEND\nBEGIN BULK\n";
        for (std::size_t i = 0; i < mesh.points.size(); ++i) {
            text += std::format("GRID    {:>8}{:>8}", i + 1, "");
            for (const double x : mesh.points[i]) {
                // 1234.-4 is Nastran's way of writing 1234e-4.
                text += std::format("{:>8}", std::format("{:.0f}.-4", std::round(1e4 * x)));
            }
            text += "\n";
        }
        for (std::size_t i = 0; i < mesh.tets.size(); ++i) {
            const auto& t = mesh.tets[i];
            text += std::format("CTETRA,{},{},{},{},{},{}\n", i + 1, i < 5 ? 1 : 2, t[0] + 1, t[1] + 1,
                                t[2] + 1, t[3] + 1);
        }
        REQUIRE(files::write_safely(folder.path() / name, text + "ENDDATA\n"));
        const auto read = geometry::read_mesh(folder.path() / name, unit("m"));
        if (!read) FAIL(read.problem().text);
        CHECK((read.value().tets == mesh.tets));
        double farthest = 0.0;
        for (std::size_t i = 0; i < mesh.points.size(); ++i) {
            farthest = std::max(farthest, geometry::length(read.value().points[i] - mesh.points[i]));
        }
        CHECK(farthest < 1e-4);
        CHECK(members_of(read.value()).at("solid 1").tets.size() == 5);
    }
    SECTION("VTU as VTK itself writes it, as text and as base64, with notes inside its lists") {
        name = "a.vtu";
        const bool packed = GENERATE(false, true);
        const auto list = [&]<class T>(std::string_view type, std::string_view title,
                                       const std::vector<T>& values) {
            std::string content;
            if (packed) {
                content = base64(values);
            } else {
                for (const auto x : values) content += std::format("{} ", +x);
            }
            return std::format(
                "<DataArray type=\"{}\" Name=\"{}\" format=\"{}\">\n  {}\n"
                "<InformationKey name=\"L2_NORM_RANGE\" location=\"vtkDataArray\"><Value>1</Value>"
                "</InformationKey></DataArray>\n",
                type, title, packed ? "binary" : "ascii", content);
        };
        std::vector<double> points;
        std::vector<std::int64_t> corners, ends;
        for (const auto& p : mesh.points) points.insert(points.end(), p.begin(), p.end());
        for (const auto& t : mesh.tets) {
            corners.insert(corners.end(), t.begin(), t.end());
            ends.push_back(static_cast<std::int64_t>(corners.size()));
        }
        text = std::format(
            "<?xml version=\"1.0\"?>\n<VTKFile type=\"UnstructuredGrid\" version=\"0.1\" "
            "byte_order=\"LittleEndian\" header_type=\"UInt32\">\n<UnstructuredGrid>\n"
            "<Piece NumberOfPoints=\"{}\" NumberOfCells=\"{}\">\n<PointData></PointData>\n<Points>\n",
            mesh.points.size(), mesh.tets.size());
        text += list("Float64", "Points", points) + "</Points>\n<Cells>\n" +
                list("Int64", "connectivity", corners);
        text += list("Int64", "offsets", ends) +
                list("UInt8", "types", std::vector<std::uint8_t>(ends.size(), 10));
        text += "</Cells>\n</Piece>\n</UnstructuredGrid>\n</VTKFile>\n";
        REQUIRE(files::write_safely(folder.path() / name, text));
        const auto read = geometry::read_mesh(folder.path() / name, unit("m"));
        if (!read) FAIL(read.problem().text);
        CHECK((read.value().tets == mesh.tets));
        CHECK((read.value().points == mesh.points));
        const auto place = text.find("byte_order");
        text.insert(place, "compressor=\"vtkLZ4DataCompressor\" ");
        REQUIRE(files::write_safely(folder.path() / name, text));
        const auto unknown = geometry::read_mesh(folder.path() / name, unit("m"));
        CHECK(unknown.ok() != packed);
        if (!unknown) CHECK_THAT(unknown.problem().text, ContainsSubstring("vtkLZ4DataCompressor"));
    }
    SECTION("VTK as text, with whole numbers for materials") {
        name = "a.vtk";
        text = std::format(
            "# vtk DataFile Version 2.0\nbone\nASCII\nDATASET UNSTRUCTURED_GRID\nPOINTS {} double\n",
            mesh.points.size());
        for (const auto& p : mesh.points) text += std::format("{} {} {}\n", p[0], p[1], p[2]);
        text += std::format("CELLS {} {}\n", mesh.tets.size(), 5 * mesh.tets.size());
        for (const auto& t : mesh.tets) text += std::format("4 {} {} {} {}\n", t[0], t[1], t[2], t[3]);
        text += std::format("CELL_TYPES {}\n", mesh.tets.size());
        for (std::size_t i = 0; i < mesh.tets.size(); ++i) text += "10\n";
        text += std::format("CELL_DATA {}\nSCALARS material int 1\nLOOKUP_TABLE default\n", mesh.tets.size());
        for (std::size_t i = 0; i < mesh.tets.size(); ++i) text += i < 7 ? "3\n" : "4\n";
        REQUIRE(files::write_safely(folder.path() / name, text));
        const auto read = geometry::read_mesh(folder.path() / name, unit("m"));
        if (!read) FAIL(read.problem().text);
        CHECK((read.value().tets == mesh.tets));
        CHECK((read.value().points == mesh.points));
        CHECK(members_of(read.value()).at("material 3").tets.size() == 7);
    }
}
