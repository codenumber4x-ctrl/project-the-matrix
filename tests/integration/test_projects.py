"""Projects as Python objects: thin, but each word must reach its command."""

import json

import numpy as np
import pytest
from matrix import _core

import matrix as mx

COARSE = {"size": "20 mm", "max_change": "2 mm"}


@pytest.fixture(autouse=True)
def own_folders(tmp_path, monkeypatch, place):
    for name in ("CONFIG", "STATE", "CACHE"):
        monkeypatch.setenv(f"XDG_{name}_HOME", str(tmp_path / name.lower()))


@pytest.fixture
def leg(tmp_path, femur):
    with mx.new(tmp_path / "leg") as project:
        project.import_file(femur, units="mm", kind="bone", name="femur")
        yield project


def last(project) -> tuple[str, dict]:
    line = project.history()[-1]
    return line["command"], line["inputs"]


def test_items_can_be_read_and_changed(leg):
    femur = leg["femur"]
    assert (femur.id, femur.kind, femur.state, femur.tags, femur.suppressed) == ("part-1", "part", "ok", [], False)
    assert femur.file.is_file() and femur["low_m"][2] < femur.high_m[2]
    with pytest.warns(UserWarning, match="new field"):
        femur.density = "1900 kg/m^3"
    assert femur.density == "1900 kg/m^3" and last(leg)[0] == "SetValue"
    with pytest.raises(mx.MatrixError, match="density"):
        femur.densty = "2000 kg/m^3"
    with pytest.raises(AttributeError):
        femur.kind = "mesh"
    with pytest.raises(AttributeError, match="colour"):
        print(femur.colour)

    femur.tags = ["left", "leg"]
    femur.suppressed = True
    femur.comment("look here")
    with pytest.warns(UserWarning, match="source"):
        femur.material = mx.Material("my bone", density="1950 kg/m^3")
    assert (femur.tags, femur.suppressed, femur.material) == (["left", "leg"], True, "my bone")
    assert [one.name for one in leg.materials] == ["my bone"]
    copy = femur.duplicate("other")
    assert copy.name == "other" and "other" in leg.parts and len(leg.parts) == 2
    copy.delete()
    femur.name = "thigh"
    assert leg["thigh"].id == "part-1" and "femur" not in leg.parts
    with pytest.raises(mx.MatrixError) as wrong:
        leg.studies["thigh"]
    assert wrong.value.code == "E-NOTFOUND"


def test_parameters_and_settings_of_the_project(leg):
    leg.parameters["hand_load"] = "20 N"
    leg.parameters["both"] = "2 * hand_load"
    assert dict(leg.parameters) == {"hand_load": "20 N", "both": "2 * hand_load"}
    assert mx.Q("both").to("kN") == pytest.approx(0.04)
    with pytest.raises(mx.MatrixError):
        del leg.parameters["hand_load"]  # the other one needs it
    del leg.parameters["both"]
    assert list(leg.parameters) == ["hand_load"]
    leg.settings.author = "Zoë"
    assert leg.settings.author == "Zoë" and leg.settings.licence is None
    leg.undo(2)
    assert leg.settings.author is None and len(leg.parameters) == 2
    leg.redo(2)
    assert leg.settings.author == "Zoë"


def test_a_state_can_be_marked_and_brought_back(leg):
    leg.save()
    leg["femur"].name = "thigh"
    leg.comment("all good")
    leg.revert()
    assert [part.name for part in leg.parts] == ["femur"]


def test_a_mesh_a_study_and_its_runs(leg, tmp_path):
    mesh = leg["femur"].mesh(**COARSE)
    first = mesh.elements
    assert mesh.name == "femur mesh" and first == leg.meshes["femur mesh"].elements > 0
    assert mesh.again(size="25 mm", max_change="2 mm").elements != first
    leg.undo()
    assert mesh.elements == first
    assert mx.check(tmp_path / mesh.export(tmp_path / "femur.vtu")["file"]).elements == first
    with pytest.warns(UserWarning, match="STL holds no unit"):
        leg.export_file("femur", tmp_path / "femur.stl")
    assert leg["femur"].refresh() is False and leg["femur"].repair()["changed"] is False

    study = leg.add_study("stance", leg["femur"], mesh=mesh)
    assert study.check() == []
    study["steps[0].settings.steps"] = 1
    assert study["steps[0].settings.steps"] == 1
    told = []
    with pytest.warns(UserWarning, match="not compared with a measurement"):
        run = study.run(say=told.append)
    assert run.state == "ok" and any("FEBio" in text for text in told) and "converged" in run.log()
    assert run["femur"].stress.shape == (first, 6)
    np.testing.assert_array_equal(run["femur"].von_Mises_stress, run.field("von Mises stress"))
    assert run.find("von Mises stress", largest=1)[0]["value"] == run["femur"].von_Mises_stress.max()
    assert run.checks()["passed"] is True
    with pytest.raises(mx.MatrixError, match="It has femur"):
        run["tibia"]

    study["steps[0].settings.steps"] = 400
    longer = study.run(wait=False)
    longer.stop()
    assert longer.state == "failed" and len(leg.runs) == 2
    with pytest.warns(UserWarning), pytest.raises(mx.MatrixError, match="stopped"):
        longer.watch()


def test_a_run_that_fails_is_raised_and_kept(leg):
    leg["femur"].mesh(**COARSE)
    study = leg.add_study("crushed", "femur", mesh="femur mesh")
    study["steps[0].conditions[1].value"] = ["0 N", "0 N", "-100 MN"]
    with pytest.warns(UserWarning), pytest.raises(mx.MatrixError) as wrong:
        study.run()
    assert wrong.value.code == "E-CONVERGE" and leg.runs["crushed 1"].state == "failed"


def test_things_come_from_other_projects_and_folders(leg, tmp_path):
    with mx.new(tmp_path / "other") as other:
        other.take(leg.folder, ["femur"])
        assert other["femur"].volume_m3 == leg["femur"].volume_m3
        shape = other["femur"].file
        shape.rename(tmp_path / shape.name)
        folder = other.folder
    with mx.open(folder) as other:
        assert other["femur"].state == "missing" and other.problems[0].code == "E-NOTFOUND"
        other.find_files(tmp_path)
        assert other["femur"].state == "ok"
        # The last project that was opened is the current one, until it is closed.
        assert mx.current().folder == other.folder
    assert mx.current() is None


def test_open_gives_the_project_that_is_open(leg):
    folder = leg.folder
    assert mx.open(folder).folder == mx.open(folder.with_suffix("")).folder == folder
    leg.close()
    with mx.open(folder) as again:
        assert again["femur"].kind == "part"
    with pytest.raises(mx.MatrixError):
        mx.open(folder / "nothing")


def test_the_lines_that_the_window_shows_run_as_they_stand(leg):
    """The window writes each action as project.execute(NAME, {INPUTS}). Its own test runs one in its console."""
    leg["femur"].tags = ["left"]
    leg["femur"].name = "thigh"
    lines = [f"project.execute({json.dumps(command)}, {inputs!r})" for command, inputs in [last(leg)]]
    leg.undo()
    exec("\n".join(lines), {"project": mx.current()})
    assert leg["thigh"].tags == ["left"]


def test_your_own_settings(tmp_path):
    assert mx.settings["saving.mode"] == "automatic"
    mx.settings["saving.mode"] = "on_request"
    assert [one["name"] for one in mx.settings.search(changed=True)] == ["saving.mode"]
    mx.settings.export(tmp_path / "mine.yaml")
    del mx.settings["saving.mode"]
    assert mx.settings["saving.mode"] == "automatic"
    mx.settings.import_file(tmp_path / "mine.yaml")
    assert mx.settings["saving.mode"] == "on_request"
    with pytest.raises(mx.MatrixError):
        mx.settings["saving.mode"] = "never"


def test_help_without_a_project():
    assert mx.Q("30 N/cm2").to("MPa") == pytest.approx(0.3)
    assert mx.doctor()["ready"] is True
    with pytest.raises(mx.MatrixError):
        mx.show("none.vtu")
    with pytest.raises(mx.MatrixError):
        mx.Material("bone", density="1 kg/m^3")  # there is no project


def test_every_planned_word_is_there():
    """Part of TST-CORE-111: Python. Each line that the plan and the window show names something real."""
    places = {
        "mx": mx, "project": mx.Project, "item": mx.project.Item, "part": mx.project.Part, "muscle": mx.project.Part,
        "mesh": mx.project.Mesh, "region": mx.project.Region, "study": mx.project.Study, "run": mx.project.ProjectRun,
            "camera": mx.project.Camera,
    }  # fmt: skip
    for info in _core.list_commands():
        words = info["python"].split("(")[0].split("[")[0].split(" ")[0].split(".")
        found = places[words[0]]
        assert found is not None, info["name"]
        if info["name"] == "SetValue":
            continue  # item.name = value stands for any name
        assert hasattr(found, words[1]), (info["name"], info["python"])
