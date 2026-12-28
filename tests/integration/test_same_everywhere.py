"""Part of TST-MUS-111: one study on the command line, in Python, and in the console of the window. This is a bone, and
the clicks in the window are not part of it."""

from pathlib import Path

import pytest
from ways import WAYS, Step, read_project

from matrix import _core
from matrix.cli import table

HIGHEST = {"field": "von Mises stress", "largest": 3}


def change(address: str, value: str) -> Step:
    return Step(
        ("set", f"stance.{address}={value}"),
        f'project["stance"][{address!r}] = {value!r}',
        ("SetValue", {"item": "stance", "name": address, "value": value}),
    )


def items_now(name: str) -> Step:
    return Step(("info",), 'project.info()["items"]', ("ShowInfo", {}), keep=f"items {name}", part="items")


def look(name: str) -> list[Step]:
    find = Step(
        ("results", "stance", "--find", HIGHEST["field"], "--largest", 3),
        'project["run-1"].find("von Mises stress", largest=3)',
        ("FindValues", {"run": "run-1", **HIGHEST}),
        keep=f"highest {name}",
        part="places",
    )
    return [find, items_now(name)]


def thigh_bone(folder: Path, femur: Path, mesh: Path) -> list[Step]:
    """From an empty project to a saved result that is read again."""
    project, femur, mesh = str(folder / "leg.matrix"), str(femur), str(mesh)
    shape = {"units": "mm", "kind": "bone", "name": "femur"}
    size = {"size": "20 mm", "max_change": "2 mm"}
    return [
        Step(("new", "leg"), 'project = mx.new("leg")', ("NewProject", {"path": project})),
        Step(("import", femur, "--units", "mm", "--kind", "bone", "--name", "femur"),
             f"project.import_file({femur!r}, **{shape})", ("ImportFile", {"path": femur, **shape})),
        Step(("mesh", "femur", "--size", "20 mm", "--max-change", "2 mm"),
             f'project["femur"].mesh(**{size})', ("GenerateMesh", {"parts": "femur", **size})),
        # Each new mesh is a little different, so the study takes one that is the same for all.
        Step(("import", mesh, "--part", "femur"),
             f'project["femur"].import_mesh({mesh!r})', ("ImportMesh", {"path": mesh, "part": "femur"})),
        Step(("rename", "mesh-2", "shared mesh"), 'project["mesh-2"].name = "shared mesh"',
             ("RenameItem", {"item": "mesh-2", "name": "shared mesh"})),
        Step(("study", "new", "stance", "--part", "femur", "--mesh", "shared mesh"),
             'project.add_study("stance", "femur", mesh="shared mesh")',
             ("NewStudy", {"name": "stance", "part": "femur", "mesh": "shared mesh"})),
        change("regions.low_end.along", "[0, 0.15]"),
        change("steps[0].conditions[1].value", "[0 N, 20 N, -150 N]"),
        change("material.density.value", "1850 kg/m^3"),
        change("steps[0].settings.steps", "4"),
        change("resources.cores", "1"),
        Step(("check", "stance"), 'project["stance"].check()', ("CheckStudy", {"study": "stance"}),
             keep="mistakes", part="problems"),
        Step(("run", "stance"), 'project["stance"].run()', ("RunStudy", {"study": "stance"})),
        *look("at first"),
        Step(("undo", 2), "project.undo(2)", "project.undo(2)"),
        items_now("without the run"),
        Step(("redo", 2), "project.redo(2)", "project.redo(2)"),
        Step(None, "project.save()", ("SaveProject", {})),
        Step(None, "project.close()", "project.close()"),
        Step(None, 'project = mx.open("leg.matrix")', ("OpenProject", {"path": project})),
        *look("when opened again"),
    ]  # fmt: skip


@pytest.fixture(scope="module")
def done(femur, femur_mesh, tmp_path_factory):
    """Each way does its work once, for all tests of this file."""
    kept = {}

    def do(way: str, command) -> tuple[dict, dict]:
        if way not in kept:
            folder = tmp_path_factory.mktemp("way")
            answers = WAYS[way](thigh_bone(folder, femur, femur_mesh.file), folder, command)
            for name in [name for name in answers if name.startswith("items")]:  # the file of a mesh has a name by chance
                answers[name] = [(one["id"], one["name"], one["state"]) for one in answers[name]]
            kept[way] = read_project(folder / "leg.matrix", meshed_here=("femur mesh",)), answers
        return kept[way]

    return do


@pytest.mark.parametrize("way", ["Python", "console of the window"])
def test_the_same_work_gives_the_same_project_and_numbers(way, done, command, place):
    (project, answers), (other, others) = done("command line", command), done(way, command)
    assert answers["mistakes"] == []
    assert answers["highest at first"][0]["value"] > 0
    assert answers["highest when opened again"] == answers["highest at first"]
    assert answers["items when opened again"] == answers["items at first"]
    assert [id for id, _, state in answers["items at first"] if state == "ok"] == ["part-1", "mesh-1", "mesh-2", "study-1", "run-1"]
    assert [id for id, _, _ in answers["items without the run"]] == ["part-1", "mesh-1", "mesh-2", "study-1"]
    assert project["runs"]["run-1"]["summary"]["mesh"]["elements"] > 0
    for part in project:
        assert other[part] == project[part], part
    assert others == answers


def test_every_command_has_a_word():
    """Python and the window reach each one by its name: with project.execute, and in the menu All commands."""
    has = {name for verb in table.VERBS.values() for name in verb.commands} | {name for names in table.OWN.values() for name in names}
    every = {one["name"] for one in _core.list_commands()}
    assert has <= every
    assert every - has == {"SaveProject"}  # as planned: the command line saves after each command
