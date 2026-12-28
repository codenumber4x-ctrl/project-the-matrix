#include <sys/resource.h>

#include <chrono>
#include <format>
#include <random>

#include "core/files/scratch.hpp"
#include "core/geometry/mesh/store.hpp"
#include "core/geometry/single_file.hpp"
#include "tests/anatomy.hpp"

#ifdef __SANITIZE_ADDRESS__
/// The memory checker keeps 256 MB of freed memory, which would hide what the readers use. This makes it 32
/// MB.
extern "C" const char* __asan_default_options() { return "quarantine_size_mb=32"; }
#endif

using namespace matrix;

namespace {

using Random = std::mt19937;

std::size_t below(Random& random, std::size_t end) {
    return std::uniform_int_distribution<std::size_t>(0, end - 1)(random);
}

/// Cuts, swaps, repeats, and overwrites pieces, as a bad disk, a stopped copy, or an attacker would.
std::string damage(std::string data, Random& random) {
    static const std::vector<std::string> nasty = {"-1",
                                                   "0",
                                                   "4294967296",
                                                   "9223372036854775807",
                                                   "-9223372036854775808",
                                                   "99999999999999999999999",
                                                   "1e308",
                                                   "-1e-320",
                                                   "nan",
                                                   "inf",
                                                   "$Nodes",
                                                   "$Elements",
                                                   "$EndElements",
                                                   "endsolid",
                                                   "vertex",
                                                   "f",
                                                   "f 1/2/3 -1 1",
                                                   "\n",
                                                   "\r",
                                                   " ",
                                                   std::string(3, '\0'),
                                                   "\xff\xff\xff\x7f",
                                                   "\xff\xff\xff\xff"};
    const std::size_t times = 1 + below(random, 6);
    for (std::size_t i = 0; i < times && data.size() > 4; ++i) {
        // Half of the damage goes to the start, where the counts are.
        const std::size_t at =
            below(random, random() % 2 == 0 ? data.size() : std::min(data.size(), std::size_t{200}));
        const std::size_t length = std::min(1 + below(random, 60), data.size() - at);
        switch (below(random, 7)) {
            case 0:
                data[at] = static_cast<char>(random());
                break;
            case 1:
                data[at] = static_cast<char>(data[at] ^ (1 << below(random, 8)));
                break;
            case 2:
                data.resize(at);
                break;
            case 3:
                data.erase(at, length);
                break;
            case 4:
                data.insert(at, data.substr(below(random, data.size()), 1 + below(random, 400)));
                break;
            case 5:
                data.replace(at, length, nasty[below(random, nasty.size())]);
                break;
            default:  // a whole word, so that a number becomes another number
                const auto start = std::min(data.find_first_of(" \n", at), data.size() - 1) + 1;
                const auto end = std::min(data.find_first_of(" \n", start), data.size());
                data.replace(start, end - start, nasty[below(random, nasty.size())]);
        }
    }
    return data;
}

struct Kind {
    std::string name;
    std::string good;
};

/// A small part of a real bone in every format, so that thousands of files take seconds.
std::vector<Kind> small_files() {
    const files::ScratchFolder folder;
    auto bone = tests::body_part("FJ3387");
    bone.triangles.resize(300);
    REQUIRE(geometry::write_surface(folder.path() / "a.stl", bone).ok());
    const auto binary = files::read_all(folder.path() / "a.stl").value();

    std::string text = "solid bone\n", obj;
    geometry::Mesh mesh{.points = bone.points, .tets = {}};
    for (const auto& p : bone.points) obj += std::format("v {} {} {}\n", p[0], p[1], p[2]);
    for (const auto& t : bone.triangles) {
        text += "facet normal 0 0 0\nouter loop\n";
        for (const auto corner : t) {
            const auto& p = bone.points[static_cast<std::size_t>(corner)];
            text += std::format("vertex {} {} {}\n", p[0], p[1], p[2]);
        }
        text += "endloop\nendfacet\n";
        obj += std::format("f {} {}/1/1 {}//2\n", t[0] + 1, t[1] + 1, t[2] + 1);
        mesh.tets.push_back({t[0], t[1], t[2], static_cast<std::int32_t>(bone.points.size() - 1)});
    }
    REQUIRE(geometry::write_msh(folder.path() / "a.msh", mesh).ok());
    return {{"binary.stl", binary},
            {"text.stl", text + "endsolid bone\n"},
            {"shape.obj", obj},
            {"solid.msh", files::read_all(folder.path() / "a.msh").value()}};
}

double seconds_since(std::chrono::steady_clock::time_point start) {
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
}

double largest_memory_MB() {
    rusage use{};
    ::getrusage(RUSAGE_SELF, &use);
    return static_cast<double>(use.ru_maxrss) / 1024.0;
}

}  // namespace

// Part of TST-SEC-102: STEP and project files cannot be read yet, and there is no window that must survive.
TEST_CASE("part of TST-SEC-102: thousands of randomly damaged STL, OBJ, and MSH files", "[import]") {
    const files::ScratchFolder folder;
    const auto unit = units::parse_unit("m").value();
    Random random(102);
    for (const auto& [name, good] : small_files()) {
        const auto path = folder.path() / name;
        REQUIRE(files::write_safely(path, good).ok());
        REQUIRE(geometry::check_file(path, unit).ok());
        const double before_MB = largest_memory_MB();
        std::size_t refused = 0;
        double slowest_s = 0.0;
        for (int i = 0; i < 2000; ++i) {
            const auto bad = damage(good, random);
            std::ofstream(path, std::ios::binary) << bad;
            const auto start = std::chrono::steady_clock::now();
            const auto result = geometry::check_file(path, unit);  // reads it, and looks at all that was read
            slowest_s = std::max(slowest_s, seconds_since(start));
            INFO("file number " << i << " of " << name);
            if (!result) {
                ++refused;
                REQUIRE(result.problem().code.starts_with("E-"));
                REQUIRE_FALSE(result.problem().fix.empty());
            }
        }
        const double more_MB = largest_memory_MB() - before_MB;
        WARN(name << ": 2000 damaged files of about " << good.size() / 1024 << " kB, " << refused
                  << " refused, slowest " << slowest_s << " s, " << more_MB << " MB more memory");
        CHECK(refused > 200);
        CHECK(refused < 2000);  // some damage can be read, so the parts behind the reader are tried too
        CHECK(slowest_s < 2.0);
        CHECK(more_MB < 200.0);
    }
}
