#include "core/files/fingerprint.hpp"

#include <catch2/catch_test_macros.hpp>

#include "core/files/atomic_write.hpp"
#include "core/files/scratch.hpp"

using namespace matrix;

TEST_CASE("fingerprints are those of the SHA-256 standard", "[files]") {
    // The first three are examples from FIPS 180-4 and its test files.
    CHECK(files::fingerprint_of("") == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    CHECK(files::fingerprint_of("abc") == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    CHECK(files::fingerprint_of("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq") ==
          "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
    CHECK(files::fingerprint_of(std::string(1'000'000, 'a')) ==
          "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0");

    const files::ScratchFolder folder;
    REQUIRE(files::write_safely(folder.path() / "a.txt", "abc"));
    CHECK(files::fingerprint(folder.path() / "a.txt").value() == files::fingerprint_of("abc"));
    CHECK(files::fingerprint(folder.path() / "b.txt").problem().code == "E-READ");
}
