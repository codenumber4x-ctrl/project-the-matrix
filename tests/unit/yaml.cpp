#include "core/files/yaml.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <random>

#include "core/files/atomic_write.hpp"

using namespace matrix;
using Catch::Matchers::ContainsSubstring;

namespace {

std::string example(const std::string& name) {
    return files::read_all(std::string(MATRIX_SOURCE_FOLDER) + "/examples/" + name + ".yaml").value();
}

std::string set(const std::string& text, const std::string& place, const Json& value) {
    const auto changed = yaml::set(text, yaml::parse_path(place).value(), value);
    if (!changed) return changed.problem().code + ": " + changed.problem().text;
    return changed.value();
}

std::string without(const std::string& text, const std::string& place) {
    const auto changed = yaml::remove(text, yaml::parse_path(place).value());
    if (!changed) return changed.problem().code + ": " + changed.problem().text;
    return changed.value();
}

void collect(const Json& data, const yaml::Path& path, std::vector<yaml::Path>& all) {
    if (!path.empty()) all.push_back(path);
    std::size_t place = 0;
    if (!data.is_structured()) return;
    for (const auto& [name, entry] : data.items()) {
        auto deeper = path;
        deeper.push_back(data.is_array() ? "[" + std::to_string(place++) + "]" : name);
        collect(entry, deeper, all);
    }
}

/// Random data with words that are hard to write.
Json some_data(std::mt19937& random, int depth) {
    static const std::vector<Json> words{
        "plain",  "20 N", "yes",  "null", "",    " x ",        "a: b", "a #b", "- a",   "-5 N",
        "-",      "--",   "---",  "5",    "1e3", "2026-12-27", "[x]",  "it's", "\"q\"", "µm",
        "a\nb\n", "#",    "key:", "~",    "1_0", "*a",         "&a",   "!a",   "%",     "@",
        "a,b",    "a\tb", 5,      -3,     0.25,  1e-9,         true,   nullptr};
    const auto one_of = [&](std::size_t count) {
        return std::uniform_int_distribution<std::size_t>(0, count - 1)(random);
    };
    const auto kind = depth == 0 ? 0 : one_of(3);
    if (kind == 0) return words[one_of(words.size())];
    Json data = kind == 1 ? Json::array() : Json::object();
    for (std::size_t i = one_of(5); i > 0; --i) {
        const Json entry = some_data(random, depth - 1);
        if (kind == 1) {
            data.push_back(entry);
        } else {
            const Json name = words[one_of(32)];
            if (name != "[x]") data[name.get<std::string>()] = entry;  // it would look like a place in a list
        }
    }
    return data;
}

}  // namespace

TEST_CASE("any data is the same after writing and reading", "[yaml]") {
    std::mt19937 random(1);
    for (int round = 0; round < 3000; ++round) {
        const Json data = some_data(random, 4);
        for (const auto& text : {yaml::write(data), yaml::write_short(data)}) {
            const auto back = yaml::read(text, "test");
            CAPTURE(text, data.dump());
            REQUIRE(back.ok());
            REQUIRE(back.value() == data);
            REQUIRE(yaml::write(back.value()) == yaml::write(data));
        }
    }
}

TEST_CASE("words mean what YAML 1.2 says", "[yaml]") {
    const auto data = yaml::read(
        "a: 5\nb: 0.45\nc: 20 N\nd: true\ne: yes\nf: ~\ng: '5'\nh: \"true\"\ni: 1.5e3\nj: -7\nk: 1.2.3\nl: "
        ".5\n",
        "test");
    REQUIRE(data.ok());
    CHECK(
        data.value().dump() ==
        R"({"a":5,"b":0.45,"c":"20 N","d":true,"e":"yes","f":null,"g":"5","h":"true","i":1500.0,"j":-7,"k":"1.2.3","l":0.5})");
}

// Part of TST-CORE-107: the mistakes of YAML itself
TEST_CASE("part of TST-CORE-107: a mistake in a file is E-CONFIG with its line", "[yaml]") {
    const auto [text, line, what] =
        GENERATE(table<std::string, int, std::string>({{"a: 1\nb: [1\nc: 2\n", 3, "end of sequence"},
                                                       {"a: 1\n b: 2\n", 2, "illegal map value"},
                                                       {"a: 1\nb: 2\na: 3\n", 3, "\"a\" is there twice"},
                                                       {"a: 1\nb: *unknown\n", 2, "anchor"},
                                                       {"a: 1\n[1, 2]: 3\n", 2, "not plain text"}}));
    const auto data = yaml::read(text, "studies/lift.yaml");
    REQUIRE_FALSE(data.ok());
    CHECK(data.problem().code == "E-CONFIG");
    CAPTURE(text, data.problem().text);
    CHECK_THAT(data.problem().text, ContainsSubstring("studies/lift.yaml, line " + std::to_string(line)));
    CHECK_THAT(data.problem().text, ContainsSubstring(what));
}

TEST_CASE("a small file that grows without limit is refused", "[yaml]") {
    std::string text = "a0: &a0 [x, x, x, x, x, x, x, x, x, x]\n";
    for (int i = 1; i < 12; ++i) {
        const auto before = "*a" + std::to_string(i - 1);
        text += "a" + std::to_string(i) + ": &a" + std::to_string(i) + " [";
        for (int k = 0; k < 10; ++k) text += (k > 0 ? ", " : "") + before;
        text += "]\n";
    }
    const auto data = yaml::read(text, "test");
    REQUIRE_FALSE(data.ok());
    CHECK_THAT(data.problem().text, ContainsSubstring("too many values"));
}

TEST_CASE("a new value replaces only the old one", "[yaml]") {
    const std::string text =
        "# a study\nstudy: lift   # its name\nsteps:\n  - id: rest\n    end_time: 0.1 s # short\n"
        "    where: {kind: hold, value: [0 N, 0 N, -684 N], of: \"a, b\"}\n"
        "  # the second\n  - id: lift\n    text: >-\n      many\n      words\n    after: [rest]\nlast:\n";
    CHECK(set(text, "steps[0].end_time", "0.2 s") == set(text, "steps[rest].end_time", "0.2 s"));
    const std::vector<std::tuple<std::string, Json, std::string, std::string>> cases{
        {"study", "hold still", "lift   # its", "hold still   # its"},
        {"steps[0].end_time", "0.25 s", "0.1 s # short", "0.25 s # short"},
        {"steps[0].where.value[2]", "-5 N", "-684 N]", "-5 N]"},
        {"steps[0].where.value", {"1 N", "2 N"}, "[0 N, 0 N, -684 N]", "[1 N, 2 N]"},
        {"steps[0].where.of", "c", "\"a, b\"", "c"},
        {"steps[0].where.of", "c: d", "\"a, b\"", "\"c: d\""},
        {"steps[lift].text", "one", ">-\n      many\n      words", "one"},
        {"steps[1].after[0]", "lift", "[rest]", "[lift]"},
        {"last", 3, "last:", "last: 3"}};
    for (const auto& [place, value, before, after] : cases) {
        std::string expected = text;
        expected.replace(expected.find(before), before.size(), after);
        CAPTURE(place);
        CHECK(set(text, place, value) == expected);
    }
}

TEST_CASE("new fields and entries come after the others", "[yaml]") {
    const std::string text =
        "a:\n  b: 1  # one\n\n# about c\nc: {d: 1}\ne: [1, 2]\nf: []\ng:\n- x: 1\n- x: 2\n";
    CHECK(set(text, "a.new", "20 N") ==
          "a:\n  b: 1  # one\n  new: 20 N\n\n# about c\nc: {d: 1}\ne: [1, 2]\nf: []\ng:\n- x: 1\n- x: 2\n");
    CHECK_THAT(set(text, "c.new", true), ContainsSubstring("c: {d: 1, new: true}\n"));
    CHECK_THAT(set(text, "e[2]", 3), ContainsSubstring("e: [1, 2, 3]\n"));
    CHECK_THAT(set(text, "f[0]", 3), ContainsSubstring("f: [3]\n"));
    CHECK_THAT(set(text, "g[2]", {{"x", 3}, {"y", "z"}}), ContainsSubstring("- x: 2\n- {x: 3, y: z}\n"));
    CHECK(set(text, "h.i[0].j", 1) == text + "h:\n  i:\n    - j: 1\n");
    CHECK(set("", "a.b", 1) == "a: {b: 1}\n");
    CHECK(set("# only this", "a", 1) == "# only this\na: 1\n");
    CHECK(set("a: 1", "b", 1) == "a: 1\nb: 1\n");
    CHECK_THAT(set(text, "e[5]", 3), ContainsSubstring("E-NOTFOUND"));
    CHECK_THAT(set(text, "e.x", 3), ContainsSubstring("E-NOTFOUND"));
}

TEST_CASE("a removed value takes its line with it", "[yaml]") {
    const std::string text =
        "a:\n  b: 1\n  c: 2 # two\nd: [1, 2, 3]\ne:\n  - id: x\n    f: 1\n  - id: y\ng: {h: 1, i: 2}\n";
    CHECK(without(text, "a.c") ==
          "a:\n  b: 1\nd: [1, 2, 3]\ne:\n  - id: x\n    f: 1\n  - id: y\ng: {h: 1, i: 2}\n");
    CHECK_THAT(without(text, "d[0]"), ContainsSubstring("d: [2, 3]\n"));
    CHECK_THAT(without(text, "d[2]"), ContainsSubstring("d: [1, 2]\n"));
    CHECK_THAT(without(text, "g.i"), ContainsSubstring("g: {h: 1}\n"));
    CHECK_THAT(without(text, "e[x]"), ContainsSubstring("e:\n  - id: y\n"));
    CHECK_THAT(without(text, "e[0].id"), ContainsSubstring("e:\n  - f: 1\n"));
    CHECK_THAT(without(text, "e[1].id"), ContainsSubstring("  - {}\n"));
    CHECK_THAT(without(text, "a.x"), ContainsSubstring("E-NOTFOUND"));
}

TEST_CASE("text that is written in an unusual way is refused, not spoiled", "[yaml]") {
    CHECK_THAT(set("a: &x {v: 1}\nb: *x\n", "b.v", 2), ContainsSubstring("E-CONFIG"));
    CHECK_THAT(set("a: &x 1\nb: *x\n", "a", 2), ContainsSubstring("E-CONFIG"));  // b would lose its value
}

// Every value of the examples is changed and removed once. The rest of the file must not move by one letter.
TEST_CASE("comments of the examples stay when any value changes", "[yaml]") {
    const std::string text = example(GENERATE(as<std::string>(), "biceps-contraction", "femur-stance"));
    std::vector<yaml::Path> all;
    collect(yaml::read(text, "test").value(), {}, all);
    CHECK(all.size() > 40);
    const auto count = [](const std::string& where) { return std::ranges::count(where, '#'); };
    for (const auto& path : all) {
        CAPTURE(yaml::to_text(path));
        const Json before = yaml::read(text, "test").value();
        const auto changed = yaml::set(text, path, "20 N");
        REQUIRE(changed.ok());
        const auto& now = changed.value();
        const auto after = yaml::read(now, "test").value();
        CHECK(*yaml::find(after, path) == "20 N");
        // What differs is one piece, where the old value was.
        const auto same_start = static_cast<std::size_t>(std::ranges::mismatch(text, now).in1 - text.begin());
        std::size_t same_end = 0;
        while (same_end < std::min(text.size(), now.size()) - same_start &&
               text[text.size() - 1 - same_end] == now[now.size() - 1 - same_end]) {
            ++same_end;
        }
        CHECK(now.substr(same_start, now.size() - same_start - same_end).size() <= 5);
        if (!yaml::find(before, path)->is_structured()) CHECK(count(now) == count(text));
        const auto removed = yaml::remove(text, path);
        REQUIRE(removed.ok());
        Json expected = before;
        REQUIRE(yaml::put(expected, path, nullptr));
        CHECK(yaml::read(removed.value(), "test").value() == expected);
    }
}

TEST_CASE("random changes of random files give the wanted data", "[yaml]") {
    std::mt19937 random(2);
    int done = 0, refused = 0;
    for (int round = 0; round < 1500; ++round) {
        Json data = some_data(random, 4);
        if (!data.is_object() || data.empty()) continue;
        std::string text = yaml::write(data);
        for (int step = 0; step < 5; ++step) {
            std::vector<yaml::Path> all;
            collect(data, {}, all);
            if (all.empty()) break;
            const auto& path = all[std::uniform_int_distribution<std::size_t>(0, all.size() - 1)(random)];
            const Json value = some_data(random, 2);
            const bool remove = step % 3 == 2;
            const auto changed = remove ? yaml::remove(text, path) : yaml::set(text, path, value);
            CAPTURE(text, yaml::to_text(path), value.dump(), remove);
            if (!changed) {
                CHECK(changed.problem().code == "E-CONFIG");
                ++refused;
                continue;
            }
            ++done;
            REQUIRE(yaml::put(data, path, remove ? nullptr : &value));
            if (data.empty()) break;  // an empty file holds nothing, and not an empty table
            REQUIRE(yaml::read(changed.value(), "test").value() == data);
            text = changed.value();
        }
    }
    CAPTURE(done, refused);
    CHECK(done > 1000);
    CHECK(refused < done / 100);
}

TEST_CASE("an address is read into its steps", "[yaml]") {
    CHECK(yaml::parse_path("steps[1].conditions[2].value").value() ==
          yaml::Path{"steps", "[1]", "conditions", "[2]", "value"});
    CHECK(yaml::to_text({"steps", "[1]", "value"}) == "steps[1].value");
    const auto wrong = GENERATE(as<std::string>(), "", ".a", "a.", "a..b", "a[1", "a[]", "a[1]b", "a.[1]");
    CAPTURE(wrong);
    CHECK_FALSE(yaml::parse_path(wrong).ok());
}
