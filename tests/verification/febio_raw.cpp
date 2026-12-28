// Parts of a study in FEBio's own words. Shapes: BodyParts3D, read from the anatomy folder.
#include <catch2/matchers/catch_matchers_string.hpp>
#include <cmath>
#include <numeric>

#include "adapters/catalogue/catalogue.hpp"
#include "adapters/febio/adapter.hpp"
#include "adapters/febio/raw.hpp"
#include "adapters/febio/raw_section.hpp"
#include "core/geometry/mesh/quality.hpp"
#include "tests/own_folders.hpp"
#include "tests/small_run.hpp"

using namespace matrix;
using Catch::Matchers::ContainsSubstring;

namespace {

const adapters::Catalogue& catalogue() {
    static const auto known = [] {
        const tests::OwnFolders own;
        return adapters::catalogue_of(*febio::make_adapter());
    }();
    if (!known) FAIL(known.problem().text);
    return *known.value();
}

constexpr const char* kSmall = R"(<?xml version="1.0" encoding="UTF-8"?>
<febio_spec version="4.0">
<Module type="solid"/>
<Control><time_steps>10</time_steps><solver type="solid"><dtol>1e-9</dtol><qn_method type="BFGS"><max_ups>0</max_ups></qn_method></solver></Control>
<Material>
<material id="1" name="bone" type="neo-Hookean"><density>1900</density><E>2e10</E><v>0.3</v></material>
</Material>
<Boundary>
<bc type="prescribed displacement" node_set="a"><dof>x</dof></bc>
</Boundary>
<LoadData><load_controller id="1" type="loadcurve"/></LoadData>
</febio_spec>
)";

std::string with(const Json& raw) {
    const auto text = febio::add_raw(kSmall, raw, catalogue());
    if (!text) FAIL(text.problem().text);
    return text.value();
}
Problem mistake(const Json& raw) {
    const auto text = febio::add_raw(kSmall, raw, catalogue());
    REQUIRE_FALSE(text);
    return text.problem();
}

}  // namespace

TEST_CASE("parts in FEBio's own words are merged into the model", "[febio][raw]") {
    const auto control =
        with({{"Control",
               {{"time_steps", 20},
                {"solver", {{"type", "solid"}, {"rtol", 0.001}, {"qn_method", {{"type", "Broyden"}}}}}}}});
    CHECK_THAT(control,
               ContainsSubstring("<time_steps>20</time_steps>") && ContainsSubstring("<rtol>0.001</rtol>") &&
                   ContainsSubstring("<dtol>1e-9</dtol>") &&
                   ContainsSubstring("<qn_method type=\"Broyden\"/>") && !ContainsSubstring("max_ups"));

    // Another type under the same ID and name, so that references stay good. Conditions are added.
    const auto material = with(
        {{"Material", {{"material", {{"id", 1}, {"type", "isotropic elastic"}, {"E", 5}, {"v", 0.2}}}}}});
    CHECK_THAT(material, ContainsSubstring("<material id=\"1\" name=\"bone\" type=\"isotropic elastic\">") &&
                             !ContainsSubstring("neo-Hookean"));
    const auto more =
        with({{"Boundary", {{"bc", {{"type", "zero displacement"}, {"node_set", "b"}, {"x_dof", true}}}}}});
    CHECK_THAT(more,
               ContainsSubstring("node_set=\"a\"") &&
                   ContainsSubstring("<bc node_set=\"b\" type=\"zero displacement\">\n<x_dof>1</x_dof>"));

    // A new section goes to its place, and lists of features give several elements.
    const auto loads = with({{"Loads",
                              {{"body_load",
                                {{{"type", "body force"}, {"force", {{"lc", 1}, {"value", {0, 0, -9.5}}}}},
                                 {{"type", "const"}, {"z", 1}}}}}}});
    CHECK_THAT(loads, ContainsSubstring("<force lc=\"1\">0,0,-9.5</force>") &&
                          ContainsSubstring("<body_load type=\"const\">"));
    CHECK(loads.find("</Boundary>") < loads.find("<Loads>"));
    CHECK(loads.find("</Loads>") < loads.find("<LoadData>"));
    CHECK(with(Json()) == kSmall);
    CHECK(with(Json::object()) == kSmall);
}

TEST_CASE("a wrong name in FEBio's own words is refused with the right one", "[febio][raw]") {
    CHECK_THAT(mistake({{"Load", Json::object()}}).text, ContainsSubstring("Did you mean \"Loads\"?"));
    CHECK_THAT(mistake({{"Loads", {{"bodyload", {{"type", "const"}}}}}}).text,
               ContainsSubstring("body_load"));
    CHECK_THAT(mistake({{"Material", {{"material", {{"type", "neo-Hokean"}}}}}}).text,
               ContainsSubstring("Did you mean \"neo-Hookean\"?"));
    const auto setting = mistake({{"Control", {{"solver", {{"type", "solid"}, {"dtoll", 1}}}}}});
    CHECK(setting.code == "E-NOTFOUND");
    CHECK_THAT(setting.text, ContainsSubstring("dtoll") && ContainsSubstring("Did you mean \"dtol\"?"));
    CHECK(mistake({{"Control", 5}}).code == "E-INPUT");
    CHECK(mistake(Json::array({1})).code == "E-INPUT");
}

TEST_CASE("changed settings of a project reach every feature that has them", "[febio][raw]") {
    const auto text = febio::add_settings(
        kSmall,
        {{"solver/solid.dtol", 0.5}, {"analysis/solid.plot_stride", 3}, {"material/neo-Hookean.v", 0.1}},
        catalogue());
    REQUIRE(text);
    CHECK_THAT(text.value(), ContainsSubstring("<dtol>0.5</dtol>") &&
                                 ContainsSubstring("<plot_stride>3</plot_stride>") &&
                                 ContainsSubstring("<v>0.1</v>") && ContainsSubstring("<Control>"));
    CHECK(febio::add_settings(kSmall, {{"solver/solid.nothing", 1}}, catalogue()).problem().code ==
          "E-NOTFOUND");
}

// FEBio reads each of them from a file only inside a whole model, so this covers our writing and reading.
TEST_CASE("part of TST-ADP-102: every setting of every feature can be written and read back",
          "[febio][raw]") {
    std::size_t settings = 0;
    for (const auto& feature : catalogue().features) {
        const auto kind = feature["kind"].get<std::string>();
        const std::map<std::string, std::pair<std::string, std::string>> places{
            {"material", {"Material", "material"}},
            {"load", {"Loads", "body_load"}},
            {"boundary condition", {"Boundary", "bc"}},
            {"initial condition", {"Initial", "ic"}},
            {"contact", {"Contact", "contact"}},
            {"constraint", {"Constraints", "constraint"}},
            {"load controller", {"LoadData", "load_controller"}},
            {"mesh adaptor", {"MeshAdaptor", "mesh_adaptor"}}};
        const auto place = places.find(kind);
        if (place == places.end()) continue;
        Json element{{"type", feature["name"]}};
        for (const auto& setting : feature["settings"]) element[setting["name"].get<std::string>()] = 0.125;
        const auto& [section, tag] = place->second;
        const auto made = febio::build_section(section, {{tag, element}}, "solid", catalogue());
        INFO(kind << " " << feature["name"] << " " << (made ? "" : made.problem().text));
        REQUIRE(made);
        const auto read = febio::read_element(febio::write_element(made.value()));
        REQUIRE(read);
        const auto& back = read.value().children.at(0);
        for (const auto& [name, value] : element.items()) {
            if (name == "type") continue;
            const auto child = std::ranges::find(back.children, name, &febio::Element::tag);
            CHECK((child != back.children.end() ? child->text : back.attribute(name)) == "0.125");
            ++settings;
        }
    }
    CHECK(settings > 1000);
}

// FEBio pushes against the direction of a "body force": 9.81 along z is a weight that points down.
TEST_CASE("a body force in FEBio's own words gives the weight of the bone", "[febio][raw][verification]") {
    const tests::OwnFolders own;
    auto model = tests::standing_femur(0.0);
    model.raw = {
        {"Loads",
         {{"body_load", {{"type", "body force"}, {"force", {{"lc", 1}, {"value", {0, 0, 9.81}}}}}}}}};
    model.settings = {{"analysis/solid.output_stride", 1}};
    const files::ScratchFolder folder;
    const auto solved = febio::solve(model, folder.path(), engine::Seconds(300));
    if (!solved) FAIL(solved.problem().text);
    const double weight_N = 9.81 * 1900.0 * geometry::check_quality(model.mesh).volume_m3;
    double carried_N = 0.0;
    for (const auto& force : solved.value().reaction_N) carried_N += force[2];
    INFO("carried " << carried_N << " N, weight " << weight_N << " N");
    CHECK(std::abs(carried_N - weight_N) < 1e-6 * weight_N);
}
