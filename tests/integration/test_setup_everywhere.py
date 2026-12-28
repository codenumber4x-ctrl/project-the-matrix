"""Part of TST-CORE-130: a study with regions, conditions, and saved intervals, built on the command line, in Python, and in the console
of the window. The clicks are in tests/window/test_setup.cpp, which does the same work."""

from pathlib import Path

import pytest
import yaml
from ways import WAYS, Step, read_project

KNEE, HIP = {"by": "along", "share": [0, 0.1]}, {"by": "along", "share": [0.9, 1]}
LOAD = "[0 N, 0 N, -100 N]"


def region(name: str, rule: dict) -> Step:
    return Step(("region", "add", "femur", name, yaml.safe_dump(rule, default_flow_style=True).strip()),
                f'project["femur"].name_region({name!r}, {rule!r})',
                ("NameRegion", {"part": "femur", "name": name, "faces": rule}))  # fmt: skip


def press(folder: Path, femur: Path, mesh: Path) -> list[Step]:
    project, femur, mesh = str(folder / "leg.matrix"), str(femur), str(mesh)
    shape = {"units": "mm", "kind": "bone", "name": "femur"}
    find = {"run": "run-1", "field": "movement", "largest": 3}
    return [
        Step(("new", "leg"), 'project = mx.new("leg")', ("NewProject", {"path": project})),
        Step(("import", femur, "--units", "mm", "--kind", "bone", "--name", "femur"),
             f"project.import_file({femur!r}, **{shape})", ("ImportFile", {"path": femur, **shape})),
        Step(("import", mesh, "--part", "femur"),
             f'project["femur"].import_mesh({mesh!r})', ("ImportMesh", {"path": mesh, "part": "femur"})),
        Step(("rename", "mesh-1", "shared mesh"), 'project["mesh-1"].name = "shared mesh"',
             ("RenameItem", {"item": "mesh-1", "name": "shared mesh"})),
        Step(("material", "set", "femur", "compact bone"), 'project["femur"].material = "compact bone"',
             ("SetMaterial", {"region": "femur", "material": "compact bone"})),
        region("knee", KNEE),
        region("hip", HIP),
        Step(("study", "new", "press", "--part", "femur", "--kind", "parts"),
             'project.add_study("press", "femur", kind="parts")', ("NewStudy", {"name": "press", "part": "femur", "kind": "parts"})),
        Step(("study", "condition", "press", "hold", "knee"), 'project["press"].add_condition("hold", "knee")',
             ("AddCondition", {"study": "press", "kind": "hold", "region": "knee"})),
        Step(("study", "condition", "press", "load", "hip", "--value", LOAD),
             f'project["press"].add_condition("load", "hip", {LOAD!r})',
             ("AddCondition", {"study": "press", "kind": "load", "region": "hip", "value": LOAD})),
        Step(("study", "outputs", "press", "--values", "[movement, strain]", "--every", "0.25 s"),
             'project["press"].choose_outputs(["movement", "strain"], every="0.25 s")',
             ("ChooseOutputs", {"study": "press", "values": "[movement, strain]", "every": "0.25 s"})),
        Step(("set", "press.resources.cores=1"), 'project["press"]["resources.cores"] = "1"',
             ("SetValue", {"item": "press", "name": "resources.cores", "value": "1"})),
        Step(("undo", 2), "project.undo(2)", "project.undo(2)"),
        Step(("redo", 2), "project.redo(2)", "project.redo(2)"),
        Step(("check", "press"), 'project["press"].check()', ("CheckStudy", {"study": "press"}), keep="mistakes", part="problems"),
        Step(("run", "press"), 'project["press"].run()', ("RunStudy", {"study": "press"})),
        Step(None, "project.save()", ("SaveProject", {})),
        Step(None, "project.close()", "project.close()"),
        Step(None, 'project = mx.open("leg.matrix")', ("OpenProject", {"path": project})),
        Step(("results", "press", "--find", "movement", "--largest", 3), 'project["run-1"].find("movement", largest=3)',
             ("FindValues", find), keep="highest", part="places"),
    ]  # fmt: skip


@pytest.fixture(scope="module")
def done(femur, femur_mesh, tmp_path_factory):
    kept = {}

    def do(way: str, command) -> tuple[dict, dict]:
        if way not in kept:
            folder = tmp_path_factory.mktemp("way")
            answers = WAYS[way](press(folder, femur, femur_mesh.file), folder, command)
            kept[way] = read_project(folder / "leg.matrix"), answers
        return kept[way]

    return do


@pytest.mark.parametrize("way", ["Python", "console of the window"])
def test_a_study_with_regions_is_the_same_in_every_way(way, done, command, place):
    (project, answers), (other, others) = done("command line", command), done(way, command)
    assert answers["mistakes"] == []
    assert project["runs"]["run-1"]["summary"]["saved_times_s"] == [0.25, 0.5, 0.75, 1.0]
    assert answers["highest"][0]["value"] > 0
    for part in project:
        assert other[part] == project[part], part
    assert others == answers
