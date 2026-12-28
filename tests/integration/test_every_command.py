"""Goes through the program's own list of commands, so that a new command is tested without a new test. One that needs
an input or a way that is not known here makes a test fail, and then belongs in the tables below."""

import ast
import math
from collections.abc import Callable
from pathlib import Path

import pytest

import matrix as mx
from matrix import _core
from matrix.cli import table
from matrix.project import Camera, Item, Mesh, Part, Project, ProjectRun, ProjectSettings, Region, Study
from matrix.tools import Tool

COMMANDS = {one["name"]: one for one in _core.list_commands()}
CHANGING = [name for name, one in COMMANDS.items() if one["changes_project"]]


@pytest.fixture(scope="module")
def leg(femur, femur_mesh, tmp_path_factory):
    """A project with one item of each kind, a shape with a hole, and one whose original has changed."""
    folder = tmp_path_factory.mktemp("every")
    original, holed = folder / "original.obj", folder / "holed.obj"
    lines = femur.read_text().splitlines()
    original.write_text("\n".join(lines))
    holed.write_text("\n".join(lines[:-1]))
    with pytest.MonkeyPatch.context() as own:
        for name in ("CONFIG", "STATE", "CACHE"):
            own.setenv(f"XDG_{name}_HOME", str(folder / name.lower()))
        own.setenv("MATRIX_ENGINE_FOLDER", str(tmp_path_factory.mktemp("e")))
        own.setenv("MATRIX_ENGINE_IDLE_S", "5")
        with mx.new(folder / "other") as other:
            other.import_file(femur, units="mm", name="shin")
        with mx.new(folder / "leg") as leg:
            thigh = leg.import_file(femur, units="mm", kind="muscle", name="thigh")[0]
            mesh = thigh.import_mesh(femur_mesh.file)
            mesh.name = "thigh mesh"
            study = leg.add_study("stance", thigh, mesh=mesh, kind="bone")
            study["resources.cores"] = 1
            study.run()
            thigh.name_region("knee", {"by": "along", "share": [0, 0.1]})
            thigh.name_region("hip", {"by": "along", "share": [0.9, 1]})
            leg.add_study("press", thigh, kind="parts")
            camera = leg.add_camera("front")
            for name, value in {"width": 32, "height": 32, "rays": 2}.items():
                camera[f"quality.{name}"] = value
            mx.Material("my bone", density="1900 kg/m^3")
            leg.parameters["hand_load"] = "20 N"
            leg.import_file(original, units="mm", name="from original")
            leg.import_file(holed, units="mm", name="holed")
            original.write_text("\n".join([*lines, "# changed"]))
            yield leg


def files(project: Project) -> dict[str, bytes]:
    """What the project is made of. Its cache and its runs can be made again."""
    kept = [path for path in sorted(project.folder.rglob("*")) if path.is_file()]
    names = {str(path.relative_to(project.folder)): path for path in kept}
    return {name: path.read_bytes() for name, path in names.items()
            if name.split("/")[0] not in ("cache", "runs", "history.jsonl", ".lock")}  # fmt: skip


# TST-CORE-131


def test_TST_CORE_131_every_command_has_a_word_on_the_command_line():
    """The window gets its menu "All commands" from the same list, see tests/window/test_window.cpp."""
    has = {name for verb in table.VERBS.values() for name in verb.commands}
    has |= {name for names in table.OWN.values() for name in names}
    assert has <= COMMANDS.keys()
    without = COMMANDS.keys() - has
    assert without == {"SaveProject"}
    assert COMMANDS["SaveProject"]["command_line"] == "automatic after each command"


OBJECTS = {"project": Project, "camera": Camera, "item": Item, "part": Part, "muscle": Part, "mesh": Mesh, "region": Region, "study": Study, "run": ProjectRun}
OWN_VALUES = {("project", "settings"): ProjectSettings, ("item", "name"): None}


def find_in_python(node: ast.AST):
    """The object that this piece of a line speaks of, or a class for one that a user would have."""
    if isinstance(node, ast.Name):
        return mx if node.id == "mx" else OBJECTS[node.id]
    if isinstance(node, ast.Attribute):
        owner = find_in_python(node.value)
        if owner is mx.tools and node.attr == "TOOL":
            return Tool
        if owner is Tool and node.attr == "options":
            return dict
        if owner is ProjectSettings:
            return str
        found = getattr(owner, node.attr)
        return ProjectSettings if (owner, node.attr) == (Project, "settings") else found
    if isinstance(node, ast.Call):
        called = find_in_python(node.func)
        assert callable(called)
        return called
    if isinstance(node, ast.Subscript):
        return find_in_python(node.value)
    if isinstance(node, ast.Assign):
        return find_in_python(node.targets[0])
    if isinstance(node, ast.Expr):
        return find_in_python(node.value)
    raise AssertionError(ast.dump(node))


@pytest.mark.parametrize("name", COMMANDS)
def test_TST_CORE_131_every_command_has_its_python_call(name):
    line = COMMANDS[name]["python"].replace(", ...)", ", *more)")
    find_in_python(ast.parse(line).body[0])


# TST-CORE-132

BAD_KIND = {"text": {"a": 1}, "path": 5, "paths": 5, "item": "nobody", "items": ["nobody"], "whole": "1.5", "number": "many",
            "flag": "perhaps", "choice": "none of these", "table": 5, "length": "3 N", "time": "5 mm"}  # fmt: skip
OUT_OF_RANGE = {"whole": -7, "length": "-1 mm", "time": "-1 s", "number": math.nan}


def good_inputs(leg: Project, folder: Path) -> dict[str, dict]:
    """For each command that needs inputs, some that work."""
    shape = str(leg.folder / "geometry/fj3365.obj")
    run = {"run": "run-1"}
    return {
        "NewProject": {"path": str(folder / "new")},
        "OpenProject": {"path": str(leg.folder)},
        "SetParameter": {"name": "load", "value": "3 N"},
        "SetProjectSettings": {"author": "Zoë"},
        "RenameItem": {"item": "part-1", "name": "upper leg"},
        "DuplicateItem": {"item": "study-1", "name": "stance 2"},
        "SuppressItem": {"item": "part-1"},
        "TagItem": {"item": "part-1", "tags": ["left"]},
        "AddComment": {"item": "part-1", "text": "look here"},
        "SetMaterial": {"region": "part-1", "material": "my bone"},
        "EditMaterial": {"material": "my bone", "values": {"density": "1850 kg/m^3"}},
        "SetValue": {"item": "stance", "name": "steps[0].settings.steps", "value": 3},
        "DeleteItem": {"item": "study-1"},
        "TakeItems": {"project": str(leg.folder.parent / "other.matrix"), "items": ["shin"]},
        "ConvertUnit": {"value": "3 N", "unit": "kN"},
        "CheckFile": {"source": shape, "units": "mm"},
        "RepairFile": {"source": shape, "target": str(folder / "a.stl"), "units": "mm"},
        "ConvertFile": {"source": shape, "target": str(folder / "b.stl"), "units": "mm"},
        "MeshFile": {"source": shape, "target": str(folder / "c.msh"), "units": "mm"},
        "ImportFile": {"path": shape, "units": "mm", "name": "second"},
        "RefreshFile": {"item": "from original"},
        "RepairGeometry": {"parts": ["holed"], "largest_hole": "20 mm"},
        "ExportItem": {"item": "part-1", "target": str(folder / "d.stl")},
        "GenerateMesh": {"parts": ["part-1"], "size": "20 mm", "max_change": "2 mm"},
        "ImportMesh": {"path": str(leg.folder / leg["mesh-1"].file), "part": "part-1"},
        "MeshAgain": {"mesh": "mesh-1", "size": "20 mm", "max_change": "2 mm"},
        "MakeFibres": {"muscle": "part-1", "start": "0:0.2", "end": "0.8:1"},
        "NewStudy": {"name": "walk", "part": "part-1", "kind": "bone"},
        "NameRegion": {"part": "part-1", "name": "shaft", "faces": {"by": "along", "share": [0.4, 0.6]}},
        "MeasureRegion": {"region": "knee"},
        "AddPart": {"study": "press", "part": "holed", "rigid": True, "mesh": "thigh mesh"},
        "AddCondition": {"study": "press", "kind": "hold", "region": "knee"},
        "AddContact": {"study": "press", "a": "knee", "b": "hip"},
        "AddPhysics": {"study": "press", "feature": "load/pressure", "region": "hip", "values": {"pressure": "3 kPa"}},
        "AddStep": {"study": "press", "name": "later"},
        "SetCurve": {"study": "press", "name": "ramp", "points": [["0 s", 0], ["1 s", 1]]},
        "ChooseOutputs": {"study": "press", "every": "0.5 s"},
        "CheckStudy": {"study": "study-1"},
        "RunStudy": {"study": "study-1"},
        "StopRun": run,
        "ResumeRun": run,
        "WatchRun": run,
        "ResumeRun": run,
        "DescribeTool": {"tool": "febio"},
        "SearchTools": {"words": "bone"},
        "GetOption": {"tool": "febio"},
        "SetSolverOption": {"tool": "febio", "name": "solver/solid.dtol", "value": "1e-6"},
        "CallTool": {"tool": "febio", "function": "info"},
        "RunTool": {"tool": "febio"},
        "LinkTool": {"tool": "febio"},
        "OpenTool": {"tool": "febio"},
        "ReadResult": run,
        "FindValues": run | {"field": "stress"},
        "CheckResult": run,
        "CompareRuns": run | {"other": "run-1"},
        "ViewFile": {"file": str(leg.folder / "runs/run-1/result.vtu")},
        "SavePicture": run | {"target": str(folder / "e.png")},
        "NewCamera": {"name": "side", "view": "left"},
        "AddLight": {"camera": "front", "kind": "area", "place": ["1 m", "-1 m", "1 m"]},
        "RenderImage": {"camera": "front"},
        "CheckCamera": {"camera": "front"},
        "Plot": run | {"field": "stress"},
    }


def same(now: dict[str, bytes], then: dict[str, bytes]) -> bool:
    """Shapes that no part uses any more may stay."""
    return {name: text for name, text in now.items() if name in then or not name.startswith("geometry/")} == then


def refuse(leg: Project, command: str, inputs: dict, about: str) -> None:
    before, actions = files(leg), len(leg._session.history())
    with pytest.raises(mx.MatrixError) as wrong:
        leg.execute(command, inputs)
    error = wrong.value
    assert error.code.startswith("E-") and error.text and error.fix, about
    assert about in f"{error.text} {error.fix}" or "nobody" in error.text, error
    assert files(leg) == before and len(leg._session.history()) == actions


@pytest.mark.parametrize("name", COMMANDS)
def test_TST_CORE_132_every_command_refuses_bad_input(name, leg, tmp_path):
    inputs = COMMANDS[name]["inputs"]
    good = good_inputs(leg, tmp_path).get(name, {})
    assert {one["name"] for one in inputs if one["required"]} <= good.keys(), "Add inputs that work to good_inputs"
    refuse(leg, name, good | {"nonsense": 1}, "nonsense")
    for one in inputs:
        if one["required"]:
            refuse(leg, name, {key: value for key, value in good.items() if key != one["name"]}, one["name"])
        if one["kind"] != "any":
            refuse(leg, name, good | {one["name"]: BAD_KIND[one["kind"]]}, one["name"])
        if one["kind"] in OUT_OF_RANGE:
            refuse(leg, name, good | {one["name"]: OUT_OF_RANGE[one["kind"]]}, "")
    assert not list(tmp_path.iterdir())


# TST-CORE-133


def mitsuba_is_here() -> bool:
    return (Path(__file__).parents[2] / ".pixi/envs/render/bin/python").exists()


NOT_AN_ACTION = {
    "RevertProject": "takes back all actions, and has its own test",
    "ResumeRun": "needs a run without an end, and has its own test in tests/swap",
    "StopRun": "only notes what a run did", "WatchRun": "only notes what a run did", "ListRuns": "only notes what a run did",
    "ResumeRun": "goes on with a run that was stopped, and the run here is finished",
}  # fmt: skip


def changing() -> list:
    """Mitsuba is in an environment of its own, so its command cannot run where that is missing."""
    without = pytest.mark.skipif(not mitsuba_is_here(), reason="Run: pixi install -e render")
    names = [name for name in CHANGING if name not in NOT_AN_ACTION]
    return [pytest.param(name, marks=without if name == "RenderImage" else ()) for name in names]


@pytest.mark.parametrize("name", changing())
def test_TST_CORE_133_every_change_can_be_undone(name, leg, tmp_path):
    before, count = files(leg), len([one for one in leg._session.history() if not one["undone"]])
    leg.execute(name, good_inputs(leg, tmp_path)[name])
    after = files(leg)
    assert after != before, "The inputs in good_inputs change nothing"
    leg.undo()
    assert same(files(leg), before)
    leg.redo()
    assert files(leg) == after
    leg.undo()
    assert same(files(leg), before)
    assert len([one for one in leg._session.history() if not one["undone"]]) == count
