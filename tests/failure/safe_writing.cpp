#include <fcntl.h>
#include <sched.h>
#include <signal.h>
#include <sys/mount.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <chrono>
#include <fstream>
#include <functional>
#include <random>
#include <thread>

#include "core/files/atomic_write.hpp"
#include "core/files/scratch.hpp"

namespace fs = std::filesystem;
using namespace matrix;

namespace {

std::size_t files_in(const fs::path& folder) {
    return static_cast<std::size_t>(std::distance(fs::directory_iterator(folder), fs::directory_iterator()));
}

/// Runs `work` in a second process, so limits set there do not reach the other tests.
int in_child(const std::function<int()>& work) {
    const pid_t child = ::fork();
    REQUIRE(child >= 0);
    if (child == 0) ::_exit(work());
    int status = 0;
    REQUIRE(::waitpid(child, &status, 0) == child);
    return WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
}

void put(const char* path, const std::string& text) { std::ofstream(path) << text; }

/// Writes too much while an old file is there. 0 if all is as promised.
int overfill(const fs::path& folder) {
    const auto path = folder / "study.txt";
    if (!files::write_safely(path, "old").ok()) return 1;
    const auto result = files::write_safely(path, std::string(1 << 20, 'x'));
    if (result.ok()) return 2;
    if (result.problem().code != "E-DISK" || result.problem().fix.empty()) return 3;
    if (files::read_all(path).value() != "old") return 4;
    if (files_in(folder) != 1) return 5;
    return 0;
}

}  // namespace

TEST_CASE("a file is written and replaced whole", "[files]") {
    const files::ScratchFolder folder;
    const auto path = folder.path() / "a name with spaces.txt";
    const std::string with_zero("a\0b", 3);
    REQUIRE(files::write_safely(path, with_zero).ok());
    CHECK(files::read_all(path).value() == with_zero);
    REQUIRE(files::write_safely(path, "").ok());
    CHECK(files::read_all(path).value().empty());
    CHECK(files_in(folder.path()) == 1);
}

TEST_CASE("a missing folder gives E-DISK", "[files]") {
    const files::ScratchFolder folder;
    const auto result = files::write_safely(folder.path() / "missing" / "study.txt", "new");
    REQUIRE_FALSE(result.ok());
    CHECK(result.problem().code == "E-DISK");
    CHECK_THAT(result.problem().text, Catch::Matchers::ContainsSubstring("No such file"));
}

TEST_CASE("a place for temporary files that does not exist gives E-DISK", "[files]") {
    const char* set = std::getenv("TMPDIR");
    const std::string before = set != nullptr ? set : "";
    ::setenv("TMPDIR", "/no/such", 1);
    const auto result = files::ScratchFolder::make();
    before.empty() ? ::unsetenv("TMPDIR") : ::setenv("TMPDIR", before.c_str(), 1);
    REQUIRE_FALSE(result.ok());
    CHECK(result.problem().code == "E-DISK");
    CHECK_THAT(result.problem().text, Catch::Matchers::ContainsSubstring("/no/such"));
    CHECK_THAT(result.problem().fix, Catch::Matchers::ContainsSubstring("TMPDIR"));
}

TEST_CASE("a target that is a folder gives E-DISK and leaves nothing behind", "[files]") {
    const files::ScratchFolder folder;
    fs::create_directory(folder.path() / "study");
    const auto result = files::write_safely(folder.path() / "study", "new");
    REQUIRE_FALSE(result.ok());
    CHECK(result.problem().code == "E-DISK");
    CHECK(files_in(folder.path()) == 1);
}

TEST_CASE("a write that stops half way leaves the old file", "[files]") {
    const files::ScratchFolder folder;
    CHECK(in_child([&] {
              ::signal(SIGXFSZ, SIG_IGN);
              const rlimit limit{100'000, 100'000};
              ::setrlimit(RLIMIT_FSIZE, &limit);
              return overfill(folder.path());
          }) == 0);
}

TEST_CASE("a full disk leaves the old file", "[files]") {
    constexpr int kNotAllowed = 77;
    const files::ScratchFolder folder;
    const int result = in_child([&] {
        // A very small disk that only this process sees.
        const auto user = std::to_string(::getuid()), group = std::to_string(::getgid());
        if (::unshare(CLONE_NEWUSER | CLONE_NEWNS) != 0) return kNotAllowed;
        put("/proc/self/setgroups", "deny");
        put("/proc/self/uid_map", "0 " + user + " 1");
        put("/proc/self/gid_map", "0 " + group + " 1");
        ::mount(nullptr, "/", nullptr, MS_REC | MS_PRIVATE, nullptr);
        if (::mount("tmpfs", folder.path().c_str(), "tmpfs", 0, "size=64k") != 0) return kNotAllowed;
        return overfill(folder.path());
    });
    if (result == kNotAllowed) SKIP("This computer does not let a test make a small disk of its own");
    CHECK(result == 0);
}

// Part of TST-CORE-103: one file, not yet a whole project.
TEST_CASE("part of TST-CORE-103: a save stopped at 100 random moments", "[files]") {
    const files::ScratchFolder folder;
    const auto path = folder.path() / "study.txt";
    const std::string versions[] = {std::string(3'000'000, 'a'), std::string(2'000'000, 'b')};
    REQUIRE(files::write_safely(path, versions[0]).ok());

    std::mt19937 random(103);
    std::uniform_int_distribution wait_us(0, 30'000);
    std::size_t stopped_while_writing = 0, seen_b = 0;
    for (int round = 0; round < 100; ++round) {
        const pid_t child = ::fork();
        REQUIRE(child >= 0);
        if (child == 0) {
            for (std::size_t n = 1;; ++n) {
                if (!files::write_safely(path, versions[n % 2]).ok()) ::_exit(1);
            }
        }
        std::this_thread::sleep_for(std::chrono::microseconds(wait_us(random)));
        ::kill(child, SIGKILL);
        int status = 0;
        REQUIRE(::waitpid(child, &status, 0) == child);
        REQUIRE(WIFSIGNALED(status));
        const auto kept = files::read_all(path);
        REQUIRE(kept.ok());
        REQUIRE((kept.value() == versions[0] || kept.value() == versions[1]));
        seen_b += kept.value() == versions[1];
        for (const auto& entry : fs::directory_iterator(folder.path())) {
            if (entry.path() == path) continue;
            ++stopped_while_writing;
            fs::remove(entry.path());
        }
    }
    // Shows that the test does what it says: many stops fell inside a save, and saves did happen.
    CAPTURE(stopped_while_writing, seen_b);
    CHECK(stopped_while_writing > 20);
    CHECK(seen_b > 0);
}
