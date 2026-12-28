// The parts of the window that need no screen: names, units, curves, and Python lines.
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <algorithm>
#include <cmath>
#include <map>

#include "apps/desktop/forms/unit_field.hpp"
#include "apps/desktop/icons.hpp"
#include "apps/desktop/pages/outline.hpp"
#include "apps/desktop/panels/jobs.hpp"
#include "apps/desktop/panels/plot.hpp"
#include "apps/desktop/text.hpp"
#include "apps/desktop/view/load_shapes.hpp"
#include "apps/desktop/view/results_view.hpp"
#include "tests/window/helpers.hpp"

using namespace matrix;
using namespace matrix::desktop;

class PartsTest : public QObject {
    Q_OBJECT
  private slots:
    void field_names_are_plain() {
        const auto stress = describe_field("von Mises stress (Pa)", 1, false);
        QCOMPARE(stress.label, "Von Mises stress");
        QCOMPARE(stress.unit, "Pa");
        QVERIFY(stress.parts.empty());
        const auto movement = describe_field("movement (m)", 3, true);
        QCOMPARE(movement.label, "Movement");
        QCOMPARE(movement.parts.size(), 4U);
        QCOMPARE(movement.parts[3], "Z");
        // The order of our result files is xx yy zz xy yz xz.
        QCOMPARE(describe_field("stress (Pa)", 6, false).parts[5], "XZ");
        QCOMPARE(describe_field("volume ratio", 1, false).unit, "");
    }

    void labels_name_their_unit() {
        QCOMPARE(label_of("volume_m3"), "Volume (m³)");
        QCOMPARE(label_of("size_m"), "Size (m)");
        QCOMPARE(label_of("worst_element"), "Worst element");
        QCOMPARE(label_of("steps"), "Steps");
    }

    void units_read_well() {
        QCOMPARE(unit_for("Pa", 2.1e5).text, "kPa");
        QCOMPARE(unit_for("Pa", -1.4e7).text, "MPa");
        QCOMPARE(unit_for("m", 0.0013).text, "mm");
        QCOMPARE(0.0013 * unit_for("m", 0.0013).factor, 1.3);
        QCOMPARE(unit_for("Pa", 0).text, "Pa");
        QCOMPARE(unit_for("K", 310).factor, 1.0);
    }

    void steps_are_round() {
        const std::vector<double> expected{-10, -5, 0, 5, 10};
        QCOMPARE(round_steps(-11, 12, 5), expected);
        QCOMPARE(round_steps(0, 1, 5).size(), 6U);
        QCOMPARE(round_steps(3, 3, 5), std::vector<double>{3});
    }

    void curves_are_found_in_answers() {
        const Json full = {{"x", {{"name", "time"}, {"unit", "s"}, {"values", {0, 1, 2}}}},
                           {"y",
                            {{{"name", "force"}, {"unit", "N"}, {"values", {0, 5, 9}}},
                             {{"name", "too short"}, {"unit", "N"}, {"values", {0, 5}}}}}};
        const auto one = read_curves(full, "Force");
        QVERIFY(one.has_value());
        QCOMPARE(one->x_unit, "s");
        QCOMPARE(one->curves.size(), 1U);
        QCOMPARE(one->curves[0].y[2], 9.0);
        const auto two = read_curves({{"time_s", {0, 1}}, {"force (N)", {3, 4}}}, "Force");
        QVERIFY(two.has_value());
        QCOMPARE(two->x_name, "Time");
        QCOMPARE(two->curves[0].unit, "N");
        // A line can leave the part and come back. There is no value between, and no zero either.
        const Json holes = {{"x", {{"name", "distance"}, {"unit", "m"}, {"values", {0, 1, 2}}}},
                            {"y", {{{"name", "stress"}, {"unit", "Pa"}, {"values", {7, nullptr, 9}}}}}};
        const auto three = read_curves(holes, "Line");
        QVERIFY(three.has_value());
        QCOMPARE(three->curves[0].x, (std::vector<double>{0, 2}));
        QCOMPARE(three->curves[0].y, (std::vector<double>{7, 9}));
        QVERIFY(!read_curves({{"points", 12}}, "Check").has_value());
    }

    void plot_exports_its_values() {
        PlotView view;
        view.plot(
            {"Force", "Time", "s", {{"Hip", "N", {0, 1}, {2.5, 684}}, {"Angle", "deg", {0, 1}, {1, 2}}}});
        // One axis has one unit, so the angle stays out.
        QCOMPARE(view.data().curves.size(), 1U);
        QTemporaryDir folder;
        QVERIFY(view.export_table(folder.filePath("force.csv")));
        QFile file(folder.filePath("force.csv"));
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(QString(file.readAll()), "Time (s),\"Hip (N)\"\n0,2.5\n1,684\n");
        QVERIFY(!view.export_table(folder.filePath("no/such/folder.csv")));
    }

    void actions_have_a_python_line() {
        QCOMPARE(show_as_python({"SuppressItem", {{"item", "part-1"}, {"on", true}}}),
                 "project.execute(\"SuppressItem\", {\"item\": \"part-1\", \"on\": True})");
        QCOMPARE(show_as_python({"X", {{"a", {1, nullptr}}, {"b", {{"c", false}}}}}),
                 "project.execute(\"X\", {\"a\": [1, None], \"b\": {\"c\": False}})");
        CommandInfo info{.name = "ViewFile"};
        info.inputs = {{"file", "path", "", true, nullptr, {}}, {"zoom", "number", "", false, nullptr, {}}};
        QCOMPARE(show_as_python(info), "project.execute(\"ViewFile\", {\"file\": \"...\"})");
    }

    void states_differ_in_word_and_shape() {
        QList<QString> words;
        QList<QImage> shapes;
        for (const char* state : {"ok", "warning", "missing", "out_of_date", "running", "failed"}) {
            QVERIFY(!words.contains(look_of(state).word));
            words << look_of(state).word;
            // Without colour, the shapes must still differ.
            const auto shape =
                state_icon(state).pixmap(64, 64).toImage().convertToFormat(QImage::Format_Alpha8);
            QVERIFY(!shapes.contains(shape));
            shapes << shape;
        }
    }

    void filter_understands_its_words() {
        Item item;
        item.id = "part-7";
        item.kind = "part";
        item.name = "Biceps, long head";
        item.state = "warning";
        item.tags = {"muscle", "left"};
        for (const char* words : {"", "biceps", "long biceps", "kind:part", "kind:muscle", "state:check",
                                  "tag:left", "tag:left head", "part-7"}) {
            QVERIFY2(fits(item, words), words);
        }
        for (const char* words : {"triceps", "kind:mesh", "state:failed", "tag:right", "biceps tag:right"}) {
            QVERIFY2(!fits(item, words), words);
        }
    }

    void unit_field_shows_a_mistake_at_once() {
        UnitField field(units::kLength, false);
        QVERIFY(!field.mistake().isEmpty());
        QSignalSpy told(&field, &UnitField::checked);
        field.setText("3 N");
        QCOMPARE(told.size(), 1);
        QVERIFY(told[0][0].toString().contains("N"));
        QVERIFY(field.property("wrong").toBool());
        field.setText("3 mm");
        QVERIFY(field.mistake().isEmpty());
        QVERIFY(!field.property("wrong").toBool());
        QVERIFY(UnitField(units::kLength, true).mistake().isEmpty());
        QVERIFY(!dimension_named("no such kind").has_value());
    }

    void shapes_are_read_in_metres() {
        const auto shape = read_shape(tests::body_part_file("FJ3368"), "mm");
        QVERIFY(shape.ok());
        double box[6];
        shape.value()->GetBounds(box);
        // The upper arm bone of an adult is about 0.3 m long.
        QVERIFY(box[5] - box[4] > 0.25 && box[5] - box[4] < 0.40);
        QVERIFY(!read_shape("no-such-file.stl", "mm").ok());
        QVERIFY(!read_shape(tests::body_part_file("FJ3368"), "banana").ok());
    }

    void skin_of_a_mesh_is_its_outside() {
        QTemporaryDir folder;
        const std::filesystem::path file = folder.filePath("arm.msh").toStdString();
        const auto skin =
            geometry::read_surface(tests::body_part_file("FJ1478"), units::parse_unit("mm").value());
        geometry::Mesh mesh;
        mesh.points = skin.value().points;
        mesh.points.push_back(mesh.points.front());
        const auto last = static_cast<std::int32_t>(mesh.points.size()) - 1;
        for (const auto& t : skin.value().triangles) mesh.tets.push_back({t[0], t[1], t[2], last});
        QVERIFY(geometry::write_msh(file, mesh).ok());
        const auto drawn = read_shape(file, "m");
        QVERIFY2(drawn.ok(), drawn.ok() ? "" : drawn.problem().text.c_str());
        // Sides between two elements are inside, so only the skin is left. This muscle has one triangle
        // twice, and the two elements on it touch there.
        std::map<geometry::Triangle, int> times;
        for (auto t : skin.value().triangles) {
            std::sort(t.begin(), t.end());
            ++times[t];
        }
        const auto single =
            std::count_if(times.begin(), times.end(), [](const auto& one) { return one.second == 1; });
        QCOMPARE(static_cast<int>(skin.value().triangles.size() - static_cast<std::size_t>(single)), 2);
        QCOMPARE(drawn.value()->GetNumberOfPolys(), static_cast<vtkIdType>(single));
    }

    void colours_stay_the_same_for_a_name() {
        Item bone;
        bone.name = "Ulna";
        bone.tags = {"bone"};
        QCOMPARE(tissue_of(bone), "bone");
        QCOMPARE(colour_of(bone), colour_of(bone));
        Item muscle = bone;
        muscle.settings["tissue"] = "muscle";
        QCOMPARE(tissue_of(muscle), "muscle");
        QVERIFY(colour_of(muscle).hsvSaturation() > colour_of(bone).hsvSaturation() + 50);
    }

    void durations_are_short() {
        QCOMPARE(duration_text(2.34), "2.3 s");
        QCOMPARE(duration_text(72), "1 min 12 s");
        QCOMPARE(duration_text(3720), "1 h 2 min");
    }
};

QTEST_MAIN(PartsTest)
#include "test_parts.moc"
