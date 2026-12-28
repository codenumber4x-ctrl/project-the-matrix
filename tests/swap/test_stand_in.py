"""TST-TOOL-131: a new solver and mesher work on the command line, in Python, and in the engine.

Both live in tests/swap/stand_in and nowhere else. A library with them is loaded beside the program."""

import json
import os
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[2]
ANATOMY = Path(os.environ.get("MATRIX_ANATOMY") or ROOT / ".anatomy")

CHANGES = {"name: femur-stance": "name: femur-stance"}
SCRIPT = """
import json, sys
from matrix import _core
session = _core.Session("python")
do = lambda name, **inputs: session.execute(name, inputs)[0]
do("NewProject", path=sys.argv[1])
do("ImportFile", path=sys.argv[2], units="mm", kind="bone", name="femur")
do("NewStudy", name="stance", part="femur")
for name, value in (("mesh.mesher", "stand-in-mesher"), ("mesh.size", "6 mm"), ("steps[1].solver", "stand-in-solver")):
    do("SetValue", item="stance", name=name, value=value)
checked = do("CheckStudy", study="stance")
print(json.dumps(checked))
"""


@pytest.fixture
def environment(tmp_path):
    """Everything that is started from here knows the stand-ins."""
    libraries = f"{os.environ.get('LD_PRELOAD', '')}:{os.environ['MATRIX_STAND_IN']}".strip(":")
    own = {f"XDG_{name}_HOME": str(tmp_path / name.lower()) for name in ("CONFIG", "STATE", "CACHE")}
    engine = tmp_path / "engine"
    engine.mkdir(mode=0o700)
    return os.environ | own | {
        "LD_PRELOAD": libraries, "MATRIX_ENGINE_FOLDER": str(engine), "MATRIX_ENGINE_IDLE_S": "1",
        "MATRIX_ANATOMY": str(ANATOMY)}  # fmt: skip


@pytest.fixture
def study(tmp_path):
    """The example of a bone, for the other tools. The stand-in knows moves, but no loads."""
    text = (ROOT / "examples/femur-stance.yaml").read_text("utf-8")
    for old, new in (("mesher: ftetwild", "mesher: stand-in-mesher"), ("solver: febio", "solver: stand-in-solver"),
                     ("kind: load", "kind: move"), ("[0 N, 0 N, -684 N]", "[0 mm, 0 mm, -1 mm]")):  # fmt: skip
        assert old in text, old
        text = text.replace(old, new)
    text = text.replace("    settings:", "    save: {every: 0.25 s}\n    settings:")
    path = tmp_path / "stance.yaml"
    path.write_text(text, "utf-8")
    return path


def run(environment, *words):
    done = subprocess.run([sys.executable, *map(str, words)], env=environment, capture_output=True, text=True)
    assert done.returncode == 0, done.stdout + done.stderr
    return done.stdout


def check_result(folder: Path) -> None:
    summary = json.loads((folder / "summary.json").read_text())
    assert {"stand-in-solver", "stand-in-mesher"} <= summary["versions"].keys()
    assert not {"febio", "ftetwild"} & summary["versions"].keys()
    assert summary["results"]["largest_movement_m"] == pytest.approx(1e-3)
    assert summary["outputs_sha256"].keys() >= {"mesh.msh", "stand-in.txt", "result.vtu", "result.pvd"}
    assert (folder / "result.pvd").read_text().count("<DataSet") == 4


def test_the_command_line(environment, study, tmp_path):
    assert "0 mistakes" in (said := run(environment, "-m", "matrix", "check", study)) or "ready" in said.lower(), said
    run(environment, "-m", "matrix", "run", study, "-o", tmp_path / "out")
    check_result(tmp_path / "out")


def test_python(environment, study, tmp_path):
    run(environment, "-c", f"import matrix as mx; mx.run({str(study)!r}, {str(tmp_path / 'out')!r})")
    check_result(tmp_path / "out")


def test_the_engine(environment, study, tmp_path):
    script = f"""from matrix import _core
done, _ = _core.Session("test").execute("RunStudy", {{"study": {str(study)!r}, "folder": {str(tmp_path / "out")!r}}})
assert done["state"] == "ok", done"""
    run(environment, "-c", script)
    check_result(tmp_path / "out")


def test_the_list_of_what_does_not_fit(environment, tmp_path):
    """A study made for the first solver is given to the stand-in, which knows no loads."""
    femur = ANATOMY / "bodyparts3d/obj/FJ3365.obj"
    checked = json.loads(run(environment, "-c", SCRIPT, tmp_path / "leg.matrix", femur).splitlines()[-1])
    assert not checked["ready"]
    assert [one["text"] for one in checked["problems"]] == ['The stand-in does not know the condition "load"']
