"""The `matrix` command, run as its own program."""

import os
import re
import signal
import subprocess
import sys
import time
from pathlib import Path

import matrix as mx
import yaml
from conftest import ROOT, fingerprint
from matrix.errors import EXIT_CODES


def test_exit_codes_agree_with_the_plan():
    plan = yaml.safe_load((ROOT / "docs/modules/source/errors.yaml").read_text("utf-8"))
    assert {code: plan[code][1] for code in EXIT_CODES} == EXIT_CODES
    code = "\n".join(p.read_text("utf-8") for folder in ("core", "engine", "adapters") for p in (ROOT / folder).rglob("*.[ch]pp"))
    assert set(re.findall(r'"(E-[A-Z]+)"', code)) <= EXIT_CODES.keys()


def test_exit_codes(command, example, femur, femur_mesh, tmp_path):
    """TST-CORE-114: a wrong option, a failed check, a solver failure, and a missing tool."""
    nowhere = {"MATRIX_TOOLS": str(tmp_path / "none")}
    good = example("femur-stance", ("steps: 5", "steps: 1"))
    assert command("run", good, "--colour").code == 2
    assert command("mesh", femur, "-o", "x.msh").code == 2  # no unit
    assert command().code == 2  # there is no window yet

    missing = command("run", good, "-o", "none", **nowhere)
    assert missing.code == 5 and "pixi run -e tools" in missing.err
    assert command("doctor", **nowhere).code == 5
    assert command("check", good, **nowhere).code == 5

    wrong = example("femur-stance", ("where: hip", "where: hop"))
    assert command("check", wrong).code == 3
    assert command("run", wrong).code == 3

    crushed = example("femur-stance", ("-684 N", "-684 MN"), ("steps: 5", "steps: 1"))
    failed = command("run", crushed, "-o", "crushed", "--mesh", femur_mesh.file, "--json")
    assert failed.code == 4
    assert failed.json["code"] == "E-CONVERGE" and failed.json["fix"]
    assert (tmp_path / "crushed/error.json").is_file() and not (tmp_path / "crushed/summary.json").exists()


def test_doctor_names_what_is_missing(command, tmp_path):
    states = {one["name"]: one for one in command("doctor", "--json").json}
    assert states["febio"]["state"] == states["ftetwild"]["state"] == "installed"

    # A program whose libraries are gone, as the system reports it
    broken = tmp_path / "tools/febio/bin/febio4"
    broken.parent.mkdir(parents=True)
    broken.write_text("#!/bin/sh\nexit 127\n")
    broken.chmod(0o755)
    states = {one["name"]: one for one in command("doctor", "--json", MATRIX_TOOLS=str(tmp_path / "tools")).json}
    assert states["febio"]["state"] == "broken" and states["ftetwild"]["state"] == "missing"


def test_programs_beside_the_study_are_never_started(command, example, tmp_path):
    """A folder may come from someone else."""
    study = example("femur-stance")
    for name in ("febio/bin/febio4", "ftetwild/bin/FloatTetwild_bin"):
        planted = tmp_path / ".tools" / name
        planted.parent.mkdir(parents=True)
        planted.write_text(f"#!/bin/sh\ntouch '{tmp_path}/started'\n")
        planted.chmod(0o755)
    (tmp_path / "typer.py").write_text(f"open({str(tmp_path / 'started')!r}, 'w')")
    for words in (("check", study), ("doctor",)):
        command(*words, MATRIX_TOOLS="", PYTHONSAFEPATH="1")
    assert not (tmp_path / "started").exists()


def test_a_missing_folder_for_temporary_files_is_named(command, femur):
    told = command("mesh", femur, "-o", "x.msh", "--units", "mm", TMPDIR="/no/such")
    assert told.code == 1 and "E-DISK" in told.err and "TMPDIR" in told.err and "Traceback" not in told.err


def test_the_mesher_has_a_time_limit_of_your_own(command, femur):
    told = command("mesh", femur, "-o", "x.msh", "--units", "mm", "--size", "2 mm", "--time", "0.5 s")
    assert told.code == 4 and "Allow more time" in told.err


def test_json_holds_only_what_json_allows(command, femur, tmp_path):
    lines = femur.read_text().splitlines()
    first = next(i for i, line in enumerate(lines) if line.startswith("v "))
    lines[first] = "v 1e308 1e308 1e308"
    (tmp_path / "far.obj").write_text("\n".join(lines) + "\n")
    assert command("check", "far.obj", "--units", "mm", "--json").json["area_m2"] is None  # read strictly


def test_check_and_mesh_from_the_command_line(command, biceps, tmp_path):
    before = fingerprint(biceps)
    checked = command("check", biceps, "--units", "mm", "--json")
    report = mx.check(biceps, unit="mm")
    assert checked.code == 0 and checked.json["volume_m3"] == report.volume_m3
    meshed = command("mesh", biceps, "-o", "biceps.msh", "--units", "mm", "--size", "8 mm", "--max-change", "0.5 mm", "--json")
    assert meshed.code == 0 and meshed.json["elements"] == mx.check(tmp_path / "biceps.msh").elements
    assert command("check", "biceps.msh").code == 0
    assert fingerprint(biceps) == before


def test_python_and_command_line_give_the_same(command, example, femur_mesh, tmp_path):
    """Part of TST-MUS-111: Python and the command line. There is no window yet, and this is a bone.

    On one core, because with more the solver adds in another order each time, and the last digits differ.
    """
    study = example("femur-stance")
    one = mx.run(study, tmp_path / "python", mesh=femur_mesh.file, cores=1)
    other = command("run", study, "-o", "command", "--mesh", femur_mesh.file, "--cores", 1, "--json")
    assert other.code == 0
    assert fingerprint(tmp_path / "python/model.feb") == fingerprint(tmp_path / "command/model.feb")
    assert other.json["summary"]["results"] == one.summary["results"]
    assert fingerprint(tmp_path / "python/result.vtu") == fingerprint(tmp_path / "command/result.vtu")


def test_a_study_is_found_by_its_name(command, example, tmp_path):
    path = example("femur-stance")
    (tmp_path / "studies").mkdir()
    path.rename(tmp_path / "studies/femur-stance.yaml")
    assert command("check", "femur-stance").code == 0


def test_ending_the_command_ends_the_solver(example, femur_mesh, tmp_path):
    """Else FEBio would go on alone for hours."""
    study = example("femur-stance", ("steps: 5", "steps: 150"))
    words = ["run", study, "-o", tmp_path / "out", "--mesh", femur_mesh.file]
    started = subprocess.Popen([sys.executable, "-m", "matrix", *words],
                               stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)  # fmt: skip
    log = tmp_path / "out/messages.txt"
    until = time.monotonic() + 60
    while not (log.is_file() and "time step 2 " in log.read_text()):
        assert started.poll() is None and time.monotonic() < until
        time.sleep(0.1)
    started.send_signal(signal.SIGTERM)
    assert started.wait(20) == 128 + signal.SIGTERM
    folders = []
    for process in Path("/proc").glob("[0-9]*"):
        try:
            folders.append(os.readlink(process / "cwd"))
        except OSError:
            continue  # ended meanwhile
    assert str(tmp_path / "out") not in folders
