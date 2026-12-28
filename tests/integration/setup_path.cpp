// The whole path of a study with several parts, through the commands that window, command line, and scripts
// share.
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_vector.hpp>

#include "adapters/commands/all_commands.hpp"
#include "core/commands/session.hpp"
#include "core/files/atomic_write.hpp"
#include "core/files/scratch.hpp"
#include "core/results/reader.hpp"
#include "tests/anatomy.hpp"
#include "tests/engine_folder.hpp"

namespace fs = std::filesystem;
using namespace matrix;
using Catch::Matchers::Approx;

namespace {

/// A project with one meshed femur, made of compact bone, and two regions on it.
struct Bone {
    files::ScratchFolder scratch;
    tests::EngineFolder engine;
    fs::path folder = scratch.path() / "project";
    Session session{"python"};

    Bone() {
        add_all_commands();
        run("NewProject", {{"path", folder.string()}});
        run("ImportFile",
            {{"path", tests::body_part_file("FJ3365").string()}, {"units", "mm"}, {"name", "femur"}});
        run("GenerateMesh", {{"parts", {"femur"}}, {"size", "20 mm"}, {"max_change", "2 mm"}});
        run("SetMaterial", {{"region", "femur"}, {"material", "compact bone"}});
        name_ends();
        run("NewStudy", {{"name", "press"}, {"part", "femur"}, {"kind", "parts"}});
    }
    void name_ends() {
        run("NameRegion",
            {{"part", "femur"}, {"name", "knee"}, {"faces", {{"by", "along"}, {"share", {0, 0.1}}}}});
        run("NameRegion",
            {{"part", "femur"}, {"name", "hip"}, {"faces", {{"by", "along"}, {"share", {0.9, 1}}}}});
    }
    Json run(const std::string& name, const Json& inputs) {
        INFO(name);
        const auto done = session.execute({name, inputs});
        if (!done) FAIL(name << ": " << done.problem().text << ". " << done.problem().fix);
        return done.value().value;
    }
    Problem refused(const std::string& name, const Json& inputs) {
        const auto done = session.execute({name, inputs});
        REQUIRE_FALSE(done.ok());
        return done.problem();
    }
    std::string study() { return session.text("studies/press.yaml").value(); }
};

std::vector<double> times_in(const Json& run) {
    REQUIRE(run["state"] == "ok");
    return run["summary"]["saved_times_s"].get<std::vector<double>>();
}

}  // namespace

TEST_CASE("from a shape to saved results, with undo, save, and open again",
          "[engine][febio][ftetwild][setup]") {
    Bone bone;
    bone.run("AddCondition", {{"study", "press"}, {"kind", "hold"}, {"region", "knee"}});
    const auto before = bone.study();
    bone.run("AddCondition",
             {{"study", "press"}, {"kind", "load"}, {"region", "hip"}, {"value", {"0 N", "0 N", "-100 N"}}});
    const auto after = bone.study();
    REQUIRE(bone.session.undo().ok());
    CHECK(bone.study() == before);
    REQUIRE(bone.session.redo().ok());
    CHECK(bone.study() == after);

    bone.run("ChooseOutputs", {{"study", "press"}, {"values", {"movement", "strain"}}, {"every", "0.25 s"}});
    const auto checked = bone.run("CheckStudy", {{"study", "press"}});
    INFO(checked.dump(1));
    CHECK(checked["ready"] == true);
    const auto run = bone.run("RunStudy", {{"study", "press"}});
    INFO(run.dump(1));
    CHECK_THAT(times_in(run), Approx(std::vector{0.25, 0.5, 0.75, 1.0}));
    CHECK(run["summary"]["balance"]["passed"] == true);
}
