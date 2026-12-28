"""One bone from an empty folder to a finished result and back, through the real project, tools, and engine."""

import json
import os
import subprocess
import sys
from pathlib import Path

import numpy as np
import pytest
from conftest import engines, fingerprint

import matrix as mx
from matrix import _core

LOAD_N = 100  # on the example that NewStudy writes for a bone


def texts(folder: Path) -> dict[str, bytes]:
    """Every file that a person can read and compare. The history grows, and runs and meshes are made again."""
    return {str(path.relative_to(folder)): path.read_bytes() for path in sorted(folder.rglob("*"))
            if path.is_file() and path.relative_to(folder).parts[0] in ("project.yaml", "studies", "materials", "geometry")}  # fmt: skip


@pytest.fixture
def session(tmp_path, monkeypatch, place):
    for name in ("CONFIG", "STATE", "CACHE"):
        monkeypatch.setenv(f"XDG_{name}_HOME", str(tmp_path / name.lower()))
    session = _core.Session("python")
    yield session
    session.close()


def test_a_bone_from_file_to_result_and_back(session, place, femur, tmp_path):
    def do(command: str, **inputs) -> dict:
        return session.execute(command, inputs)[0]

    folder, original = tmp_path / "leg.matrix", fingerprint(femur)
    do("NewProject", path=str(folder), name="Leg")
    empty = texts(folder)

    # The shape
    with pytest.raises(mx.MatrixError) as unit:
        do("CheckFile", source=str(femur))
    assert unit.value.code == "E-UNIT"
    assert do("CheckFile", source=str(femur), units="mm")["problems"] == []
    do("ImportFile", path=str(femur), units="mm", kind="bone", name="femur")
    do("GenerateMesh", parts="femur", size="20 mm", max_change="2 mm")
    states = {item["name"]: item["state"] for item in session.items()}
    assert states == {"femur": "ok", "femur mesh": "ok"}

    # The study
    do("NewStudy", name="stance", part="femur", mesh="femur mesh")
    checked = do("CheckStudy", study="stance")
    assert checked["ready"] and checked["problems"] == []

    # The run, in a program of its own
    told = []
    done, notes = session.execute("RunStudy", {"study": "stance"}, lambda share, text: told.append((share, text)))
    assert done["state"] == "ok" and told[-1][0] == 1
    run = folder / "runs/run-1"
    assert Path(done["folder"]) == run
    assert json.loads((run / "run.json").read_text())["engine"] in engines(place)
    assert os.getpid() not in engines(place)
    assert not any("mesh" in text.lower() and "fTetWild" in text for _, text in told)  # it took the mesh of the project

    # The result
    read = do("ReadResult", run="run-1")
    assert {"movement", "reaction", "stress", "von Mises stress"} <= {one["name"] for one in read["fields"]}
    result = mx.open_run(run)
    assert np.abs(result.field("reaction").sum(axis=0) - [0, 0, LOAD_N]).max() < 1e-3 * LOAD_N
    highest = do("FindValues", run="run-1", field="von Mises stress", largest=1)["places"][0]["value"]
    assert highest == result.field("von Mises stress").max() > 0
    assert do("CheckResult", run="run-1")["passed"] is True

    # Files for others
    files = {"stl": "femur", "step": "femur", "vtu": "femur mesh", "inp": "femur mesh"}
    for ending, item in files.items():
        do("ExportItem", item=item, target=str(tmp_path / f"out.{ending}"), units="mm")
        back = mx.check(tmp_path / f"out.{ending}", unit="mm" if ending in ("stl", "vtu") else None)
        assert back.volume_m3 == pytest.approx(session.find(item)["settings"]["volume_m3"], rel=1e-5), ending
    do("ReadResult", run="run-1", target=str(tmp_path / "stress.csv"), field="stress")
    assert len((tmp_path / "stress.csv").read_text().splitlines()) == 2 + len(result.centres)
    do("SavePicture", run="run-1", target=str(tmp_path / "femur.png"), field="von Mises stress")
    assert (tmp_path / "femur.png").read_bytes().startswith(b"\x89PNG")

    # Back to the empty project, and forward again
    full = texts(folder)
    steps = 0
    while session.can_undo:
        session.undo()
        steps += 1
    assert steps == 4 and session.items() == []  # import, mesh, study, run
    assert texts(folder).items() >= empty.items() and not list(folder.glob("studies/*"))
    while session.can_redo:
        session.redo()
    assert texts(folder) == full
    assert {item["id"]: item["state"] for item in session.items()} == {"part-1": "ok", "mesh-1": "ok", "study-1": "ok", "run-1": "ok"}

    # In another program, later
    session.close()
    again = subprocess.run([sys.executable, "-c", AGAIN, folder], capture_output=True, text=True, timeout=60)
    assert again.returncode == 0, again.stderr
    assert json.loads(again.stdout) == {"states": ["ok"] * 4, "highest": highest}
    assert texts(folder) == full and fingerprint(femur) == original


AGAIN = """
import json, sys
from matrix import _core
session = _core.Session("python")
session.open(sys.argv[1])
found, _ = session.execute("FindValues", {"run": "run-1", "field": "von Mises stress", "largest": 1})
print(json.dumps({"states": [item["state"] for item in session.items()], "highest": found["places"][0]["value"]}))
"""
