#include <algorithm>
#include <array>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <chrono>
#include <cmath>
#include <cstring>
#include <format>
#include <random>
#include <set>

#include "core/files/scratch.hpp"
#include "core/geometry/mesh/fibres.hpp"
#include "core/geometry/mesh/quality.hpp"
#include "core/geometry/mesh/refine.hpp"
#include "core/geometry/mesh/store.hpp"
#include "core/geometry/repair/find.hpp"
#include "tests/mesh_of.hpp"
#include "tests/tool_folder.hpp"

namespace fs = std::filesystem;
using namespace matrix;
using Catch::Matchers::ContainsSubstring;
using geometry::Mesh;

namespace {

/// A text Gmsh 2.2 file with fTetWild's order of corners, which is the opposite of ours.
std::string as_msh(const Mesh& mesh) {
    std::string text = std::format("$MeshFormat\n2.2 0 8\n$EndMeshFormat\n$Nodes\n{}\n", mesh.points.size());
    for (std::size_t i = 0; i < mesh.points.size(); ++i) {
        const auto& p = mesh.points[i];
        text += std::format("{} {} {} {}\n", i + 1, p[0], p[1], p[2]);
    }
    text += std::format("$EndNodes\n$Elements\n{}\n", mesh.tets.size());
    for (std::size_t i = 0; i < mesh.tets.size(); ++i) {
        const auto& t = mesh.tets[i];
        text += std::format("{} 4 0 {} {} {} {}\n", i + 1, t[0] + 1, t[2] + 1, t[1] + 1, t[3] + 1);
    }
    return text + "$EndElements\n";
}

Outcome<Mesh> read_text(const std::string& text) {
    const files::ScratchFolder folder;
    REQUIRE(files::write_safely(folder.path() / "part.msh", text).ok());
    return geometry::read_msh(folder.path() / "part.msh");
}

template <class T>
std::vector<T> block_at(const std::string& data, std::size_t at) {
    std::uint64_t bytes = 0;
    REQUIRE(at + sizeof bytes <= data.size());
    std::memcpy(&bytes, data.data() + at, sizeof bytes);
    REQUIRE(at + sizeof bytes + bytes <= data.size());
    std::vector<T> values(bytes / sizeof(T));
    std::memcpy(values.data(), data.data() + at + sizeof bytes, bytes);
    return values;
}

/// Mean ratio by another road than ours: how far an element is from a regular one, as a matrix S.
/// Knupp 2001: 3 det(S)^(2/3) / |S|^2. S = edges of the element times the inverse edges of a regular one.
double shape_by_matrix(const Mesh& mesh, const geometry::Tet& t) {
    const auto corner = [&](std::size_t i) { return mesh.points[static_cast<std::size_t>(t[i])]; };
    const std::array<geometry::Point, 3> e{corner(1) - corner(0), corner(2) - corner(0),
                                           corner(3) - corner(0)};
    const double r3 = std::sqrt(3.0), r6 = std::sqrt(6.0);
    const std::array<geometry::Point, 3> s{e[0], (-1.0 / r3) * e[0] + (2.0 / r3) * e[1],
                                           (-1.0 / r6) * e[0] + (-1.0 / r6) * e[1] + (3.0 / r6) * e[2]};
    const double determinant = geometry::dot(s[0], geometry::cross(s[1], s[2]));
    const double size = geometry::dot(s[0], s[0]) + geometry::dot(s[1], s[1]) + geometry::dot(s[2], s[2]);
    return 3.0 * std::pow(determinant, 2.0 / 3.0) / size;
}

}  // namespace

TEST_CASE("mesh of the right tibia: skin, faults, and files", "[mesh]") {
    static const auto mesh = tests::mesh_of(tests::body_part("FJ3387"), 8.0, 0.5);
    const auto good = geometry::check_quality(mesh);
    REQUIRE(good.inverted.empty());

    SECTION("the skin is closed and encloses the sum of the elements") {
        const auto report = geometry::find_problems(geometry::surface_of(mesh));
        CHECK(report.closed());
        CHECK(report.volume_m3 > 0.0);
        CHECK(std::abs(report.volume_m3 / good.volume_m3 - 1.0) < 1e-12);
        double sum = 0.0;
        for (std::size_t n = 0; n < mesh.tets.size(); ++n) sum += geometry::volume_of(mesh, n);
        CHECK(std::abs(sum / good.volume_m3 - 1.0) < 1e-12);
    }

    SECTION("the worst element is the same by a second formula") {
        double worst = 1.0;
        std::size_t number = 0;
        for (std::size_t n = 0; n < mesh.tets.size(); ++n) {
            if (const double shape = shape_by_matrix(mesh, mesh.tets[n]); shape < worst) {
                worst = shape;
                number = n;
            }
        }
        CHECK(std::abs(good.worst_shape - worst) < 1e-12);
        CHECK(good.worst == number);
    }

    // Part of TST-MESH-101: found, named, and refused by the reader's side and by the fibres.
    // Showing it needs the window.
    SECTION("part of TST-MESH-101: the inside-out element is named") {
        const std::size_t planted = mesh.tets.size() / 3;
        auto faulty = mesh;
        std::swap(faulty.tets[planted][0], faulty.tets[planted][1]);
        CHECK(geometry::check_quality(faulty).inverted == std::vector<std::size_t>{planted});
        CHECK(geometry::check_quality(faulty).worst == planted);
        CHECK(geometry::check_quality(faulty).worst_shape == 0.0);

        const auto number = std::to_string(planted + 1);  // people count from 1, as the file does
        const auto fibres = geometry::make_fibres(faulty, {0}, {1});
        REQUIRE_FALSE(fibres.ok());
        CHECK(fibres.problem().code == "E-MESH");
        CHECK_THAT(fibres.problem().text, ContainsSubstring("lement " + number + " "));

        // The whole adapter, with a stand-in program that hands back this mesh.
        const files::ScratchFolder tools;
        const auto program = tools.path() / "ftetwild" / "bin" / "FloatTetwild_bin";
        fs::create_directories(program.parent_path());
        REQUIRE(files::write_safely(tools.path() / "faulty.msh", as_msh(faulty)).ok());
        const auto script =
            std::format("#!/bin/sh\ncp '{}' out.msh\n", (tools.path() / "faulty.msh").string());
        REQUIRE(files::write_safely(program, script).ok());
        fs::permissions(program, fs::perms::owner_all);
        const tests::ToolFolder set(tools.path());
        const auto refused =
            ftetwild::mesh(tests::body_part("FJ3387"), {.size_m = 0.008, .max_move_m = 0.0005});
        REQUIRE_FALSE(refused.ok());
        CHECK(refused.problem().code == "E-MESH");
        CHECK_THAT(refused.problem().text, ContainsSubstring("number " + number));
    }

    SECTION("a mesh file is read back as it was") {
        const auto text = as_msh(mesh);
        const auto again = read_text(text);
        REQUIRE(again.ok());
        CHECK((again.value().tets == mesh.tets));  // the other order of corners was turned into ours
        CHECK((again.value().points == mesh.points));

        std::mt19937 random(5);
        for (int i = 0; i < 40; ++i) {
            const auto cut = read_text(text.substr(0, random() % (text.size() - 13)));
            REQUIRE_FALSE(cut.ok());
            CHECK(cut.problem().code == "E-READ");
        }
        // Cut inside the last number of the last element: still a number, but not the right one.
        CHECK_FALSE(read_text(text.substr(0, text.size() - 14)).ok());
        CHECK_FALSE(read_text(text.substr(0, text.size() - 15)).ok());
        auto unknown_point = text;
        const auto end = unknown_point.rfind(" ", unknown_point.size() - 14);
        unknown_point.replace(end, 1, " 9999999");
        CHECK_FALSE(read_text(unknown_point).ok());
        CHECK_FALSE(read_text("$MeshFormat\n4.1 0 8\n$EndMeshFormat\n").ok());
    }

    SECTION("a file that also holds the skin, as Gmsh writes it, gives the same mesh") {
        const auto text = as_msh(mesh);
        const auto skin = geometry::surface_of(mesh);
        std::string extra = std::format("$Elements\n{}\n", mesh.tets.size() + skin.triangles.size() + 2);
        const auto& first = skin.triangles[0];
        extra += std::format("1 15 2 0 1 {}\n2 1 2 0 1 {} {}\n", first[0] + 1, first[0] + 1, first[1] + 1);
        for (const auto& t : skin.triangles) {
            extra += std::format("9 2 2 0 1 {} {} {}\n", t[0] + 1, t[1] + 1, t[2] + 1);
        }
        const auto start = text.find("$Elements\n");
        const auto body = text.find('\n', start + 10) + 1;
        const auto again = read_text(text.substr(0, start) + extra + text.substr(body));
        REQUIRE(again.ok());
        CHECK((again.value().tets == mesh.tets));

        const auto with_first = [&](const std::string& element) {
            return read_text(text.substr(0, body) + element + text.substr(text.find('\n', body) + 1));
        };
        const auto cube = with_first("1 5 0 1 2 3 4 5 6 7 8\n");  // eight corners
        REQUIRE_FALSE(cube.ok());
        CHECK(cube.problem().code == "E-READ");
        CHECK_THAT(cube.problem().text, ContainsSubstring("kind 5"));
        const auto begin = std::chrono::steady_clock::now();
        CHECK_FALSE(with_first("1 4 2000000000 1 2 3 4\n").ok());  // far more tags than the file holds
        CHECK(std::chrono::steady_clock::now() - begin < std::chrono::seconds(2));
        const auto skin_only = read_text(text.substr(0, start) + "$Elements\n1\n1 2 0 1 2 3\n$EndElements\n");
        REQUIRE_FALSE(skin_only.ok());
        CHECK_THAT(skin_only.problem().text, ContainsSubstring("no solid elements"));
    }

    SECTION("the result file holds every point, element, and value") {
        std::vector<double> height, volume, axis;
        for (const auto& p : mesh.points) height.push_back(p[2]);
        for (std::size_t n = 0; n < mesh.tets.size(); ++n) {
            volume.push_back(geometry::volume_of(mesh, n));
            axis.insert(axis.end(), {0.0, 0.0, 1.0});
        }
        const files::ScratchFolder folder;
        const auto path = folder.path() / "bone.vtu";
        REQUIRE(geometry::write_vtu(path, mesh,
                                    {{"height (m)", true, 1, height},
                                     {"axis", false, 3, axis},
                                     {"volume (m^3)", false, 1, volume}})
                    .ok());
        const auto data = files::read_all(path).value();
        const auto start = data.find("<AppendedData encoding=\"raw\">\n_");
        REQUIRE(start != std::string::npos);
        const auto header = data.substr(0, start);
        const auto raw = start + std::string("<AppendedData encoding=\"raw\">\n_").size();
        CHECK(data.ends_with("\n</AppendedData>\n</VTKFile>\n"));
        CHECK_THAT(header, ContainsSubstring("byte_order=\"LittleEndian\" header_type=\"UInt64\"") &&
                               ContainsSubstring(std::format("NumberOfPoints=\"{}\" NumberOfCells=\"{}\"",
                                                             mesh.points.size(), mesh.tets.size())));
        const auto place = [&](const std::string& name) {
            const auto at = header.find("Name=\"" + name + "\"");
            REQUIRE(at != std::string::npos);
            return raw + std::stoul(header.substr(header.find("offset=\"", at) + 8));
        };
        const auto points = block_at<double>(data, place("Points"));
        REQUIRE(points.size() == 3 * mesh.points.size());
        CHECK(std::equal(points.begin(), points.end(), mesh.points[0].data()));
        const auto corners = block_at<std::int32_t>(data, place("connectivity"));
        REQUIRE(corners.size() == 4 * mesh.tets.size());
        CHECK(std::equal(corners.begin(), corners.end(), mesh.tets[0].data()));
        const auto ends = block_at<std::int64_t>(data, place("offsets"));
        REQUIRE(ends.size() == mesh.tets.size());
        CHECK(ends.front() == 4);
        CHECK(ends.back() == static_cast<std::int64_t>(corners.size()));
        const auto kinds = block_at<std::uint8_t>(data, place("types"));
        CHECK((kinds == std::vector<std::uint8_t>(mesh.tets.size(), 10)));
        CHECK(header.find("height (m)") < header.find("<CellData>"));
        CHECK(header.find("volume (m^3)") > header.find("<CellData>"));
        CHECK((block_at<double>(data, place("height (m)")) == height));
        CHECK((block_at<double>(data, place("volume (m^3)")) == volume));
        CHECK((block_at<double>(data, place("axis")) == axis));
        CHECK_THAT(header, ContainsSubstring("Name=\"axis\" NumberOfComponents=\"3\""));

        height.pop_back();
        CHECK(geometry::write_vtu(path, mesh, {{"height (m)", true, 1, height}}).problem().code ==
              "E-RESULT");
    }
}

TEST_CASE("cutting elements in eight and adding middle points keep the solid", "[mesh]") {
    static const auto mesh = tests::mesh_of(tests::body_part("FJ3387"), 15.0, 1.0);
    const auto whole = geometry::find_problems(geometry::surface_of(mesh)).volume_m3;

    SECTION("ten points: each middle point is halfway and shared") {
        const auto ten = geometry::add_middle_points(mesh);
        CHECK((ten.tets == mesh.tets));
        REQUIRE(ten.middles.size() == mesh.tets.size());
        std::set<std::pair<std::int32_t, std::int32_t>> edges;
        double farthest = 0.0;
        for (std::size_t n = 0; n < ten.tets.size(); ++n) {
            for (std::size_t e = 0; e < 6; ++e) {
                const auto a = ten.tets[n][geometry::tet_edges[e][0]],
                           b = ten.tets[n][geometry::tet_edges[e][1]];
                edges.insert(std::minmax({a, b}));
                const auto at = [&](std::int32_t i) { return ten.points[static_cast<std::size_t>(i)]; };
                farthest = std::max(farthest, geometry::length(2.0 * at(ten.middles[n][e]) - at(a) - at(b)));
            }
        }
        CHECK(farthest < 1e-15);
        CHECK(ten.points.size() == mesh.points.size() + edges.size());
    }

    SECTION("elements of half the size fill the same skin") {
        const auto fine = geometry::halve_elements(mesh);
        REQUIRE(fine.tets.size() == 8 * mesh.tets.size());
        CHECK(geometry::check_quality(fine).inverted.empty());
        // The volume inside the skin does not know the elements.
        const auto skin = geometry::find_problems(geometry::surface_of(fine));
        CHECK(skin.closed());
        CHECK(std::abs(skin.volume_m3 / whole - 1.0) < 1e-12);
        double wrong_part = 0.0;
        for (std::size_t n = 0; n < fine.tets.size(); ++n) {
            wrong_part = std::max(
                wrong_part,
                std::abs(8.0 * geometry::volume_of(fine, n) / geometry::volume_of(mesh, n / 8) - 1.0));
        }
        CHECK(wrong_part < 1e-9);
    }

    SECTION("a result file names the ten points in VTK's order") {
        const auto ten = geometry::add_middle_points(mesh);
        const files::ScratchFolder folder;
        REQUIRE(geometry::write_vtu(folder.path() / "bone.vtu", ten, {}).ok());
        const auto data = files::read_all(folder.path() / "bone.vtu").value();
        const auto raw = data.find("encoding=\"raw\">\n_") + 17;
        const auto place = [&](const std::string& name) {
            const auto at = data.find("Name=\"" + name + "\"");
            return raw + std::stoul(data.substr(data.find("offset=\"", at) + 8, 20));
        };
        const auto numbers = block_at<std::int32_t>(data, place("connectivity"));
        REQUIRE(numbers.size() == 10 * ten.tets.size());
        CHECK(std::equal(ten.tets[1].begin(), ten.tets[1].end(), numbers.begin() + 10));
        CHECK(std::equal(ten.middles[1].begin(), ten.middles[1].end(), numbers.begin() + 14));
        CHECK(block_at<std::int64_t>(data, place("offsets"))[1] == 20);
        CHECK(
            (block_at<std::uint8_t>(data, place("types")) == std::vector<std::uint8_t>(ten.tets.size(), 24)));
    }
}
