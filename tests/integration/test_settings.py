"""TST-SET-130: each setting of the program is kept, has its effect, and can be set back. It goes through the program's own
list, so a new setting needs a line in EFFECTS. Those of the window are in tests/window/test_window.cpp."""

import json
import os
import time
from collections.abc import Callable
from pathlib import Path

import pytest

import matrix as mx
from matrix import _core

SETTINGS = {one["name"]: one for one in mx.settings.search()}
IN_THE_WINDOW = {"appearance.theme", "appearance.text_size"}


@pytest.fixture(autouse=True)
def own_settings(tmp_path, monkeypatch, place):
    for name in ("CONFIG", "STATE", "CACHE"):
        monkeypatch.setenv(f"XDG_{name}_HOME", str(tmp_path / name.lower()))


def copies(folder: Path) -> list[Path]:
    return sorted((folder / "cache/autosaves").glob("2*"))


def logs(tmp_path: Path) -> list[Path]:
    return sorted((tmp_path / "state").rglob("*.log"))


def on_disk_after_a_change(tmp_path: Path) -> bool:
    session = _core.Session("python")
    session.execute("NewProject", {"path": tmp_path / f"saving{time.monotonic_ns()}"})
    session.execute("SetProjectSettings", {"author": "Ada"})
    written = "Ada" in (session.folder / "project.yaml").read_text()
    session.close()
    return written


def saving_mode(tmp_path, femur):
    assert on_disk_after_a_change(tmp_path)
    yield "on_request"
    assert not on_disk_after_a_change(tmp_path)


def saving_copy_every(tmp_path, femur):
    yield 0  # a copy at each change
    with mx.new(tmp_path / "copies") as project:
        for author in ("Ada", "Zoë"):
            before = len(copies(project.folder))
            time.sleep(1.1)  # their names hold seconds
            project.settings.author = author
            assert len(copies(project.folder)) == before + 1
        mx.settings["saving.copy_every"] = 60
        time.sleep(1.1)
        project.settings.author = "Bo"
        assert len(copies(project.folder)) == before + 1
        mx.settings["saving.copy_every"] = 0


def saving_keep_copies(tmp_path, femur):
    yield 5
    mx.settings["saving.copy_every"] = 0
    with mx.new(tmp_path / "old") as project:
        project.settings.author = "Ada"
        present = copies(project.folder)[-1]
        for days, name in ((3, "new"), (8, "old")):
            stamp = time.strftime("%Y%m%dT%H%M%SZ", time.gmtime(time.time() - days * 86400))
            (present.parent / stamp).mkdir()
            (present.parent / stamp / "project.yaml").write_bytes((present / "project.yaml").read_bytes())
            old = present.parent / stamp
        time.sleep(1.1)
        project.settings.author = "Bo"
        assert not old.exists() and any(copy.name < present.name for copy in copies(project.folder))


def saving_before_run(tmp_path, femur):
    yield False
    mx.settings["saving.mode"] = "on_request"
    for before_run in (False, True):
        mx.settings["saving.before_run"] = before_run
        with mx.new(tmp_path / f"run{before_run}") as project:
            project.import_file(femur, units="mm", name="femur")
            text = project.folder / "project.yaml"
            assert "femur" not in text.read_text()
            _, notes = project.execute("GenerateMesh", {"parts": "femur", "size": "20 mm", "max_change": "2 mm"})
            assert any("saved before" in note.text for note in notes) == before_run
            assert ("femur" in text.read_text()) == before_run
    mx.settings["saving.before_run"] = False


def units_show(tmp_path, femur):
    yield ["cm", "kN", "kPa"]
    with mx.new(tmp_path / "units") as project:
        assert project.settings.units == {"show": ["cm", "kN", "kPa"]}


def computing_cores(tmp_path, femur):
    yield 2
    with mx.new(tmp_path / "cores") as project:
        project.import_file(femur, units="mm", name="femur")
        study = project.add_study("stance", "femur")
        text = project.folder / "studies/stance.yaml"
        assert cores_of(text) == 2  # the study says so itself
        study["resources.cores"] = 1
        assert cores_of(text) == 1
        text.write_text(text.read_text().split("\nresources:")[0] + "\n")
        assert cores_of(text) == 2
        mx.settings["computing.cores"] = 0
        assert cores_of(text) == max(1, len(os.sched_getaffinity(0)) - 1)
        mx.settings["computing.cores"] = 2


def cores_of(study: Path) -> int:
    return _core.cores_of_study(study)


def privacy_trusted_folders(tmp_path, femur):
    (tmp_path / "mine").mkdir()
    yield [str(tmp_path / "mine")]
    assert _core.is_trusted(tmp_path / "mine") and not _core.is_trusted(tmp_path)


def privacy_new_projects(tmp_path, femur):
    (tmp_path / "other").mkdir()
    yield "never"
    with pytest.raises(mx.MatrixError) as wrong:
        _core.Session("python").execute("TrustProject", {"path": tmp_path / "other"})
    assert wrong.value.code == "E-DECLINED"


def do_something(tmp_path: Path) -> None:
    with mx.new(tmp_path / f"day{time.monotonic_ns()}") as project:
        project.settings.author = "Ada"


def logs_detail(tmp_path, femur):
    def written() -> int:
        before = sum(log.stat().st_size for log in logs(tmp_path))
        do_something(tmp_path)
        return sum(log.stat().st_size for log in logs(tmp_path)) - before

    normal = written()
    assert normal > 0
    mx.settings["logs.detail"] = "everything"
    assert written() > normal
    yield "faults"
    assert written() == 0


def old_logs(tmp_path: Path) -> list[Path]:
    """A new day begins, which is when old logs go."""
    present = logs(tmp_path)[-1]
    text = present.read_text() * 200
    present.unlink()
    days = [time.strftime("%Y-%m-%d", time.gmtime(time.time() - day * 86400)) for day in (2, 9)]
    made = [present.with_name(f"{day}.log") for day in days]
    for log in made:
        log.write_text(text)
    do_something(tmp_path)
    return [log for log in made if log.exists()]


def logs_keep(tmp_path, femur):
    do_something(tmp_path)
    assert len(old_logs(tmp_path)) == 2
    yield 5
    assert len(old_logs(tmp_path)) == 1


def logs_size(tmp_path, femur):
    do_something(tmp_path)
    yield 0.001
    assert old_logs(tmp_path) == []


def solver_tissue(tmp_path, femur):
    yield "another"
    with mx.new(tmp_path / "solver") as project:
        assert project.settings.solver == "another"


def solver_flow(tmp_path, femur):
    yield "another"
    session = _core.Session("python")
    session.execute("NewProject", {"path": str(tmp_path / "water.matrix")})
    with pytest.raises(mx.MatrixError) as wrong:
        session.execute("NewStudy", {"name": "channel", "kind": "channel"})
    session.close()
    assert wrong.value.code == "E-INPUT" and "another" in wrong.value.text


def mesh_mesher(tmp_path, femur):
    yield "another"
    with pytest.raises(mx.MatrixError) as wrong:
        _core.Session("python").execute("MeshFile", {"source": femur, "target": tmp_path / "a.vtu", "units": "mm"})
    assert wrong.value.code == "E-INPUT" and "another" in wrong.value.text


EFFECTS: dict[str, Callable] = {
    "saving.mode": saving_mode, "saving.copy_every": saving_copy_every, "saving.keep_copies": saving_keep_copies,
    "saving.before_run": saving_before_run, "units.show": units_show, "computing.cores": computing_cores,
    "privacy.trusted_folders": privacy_trusted_folders, "privacy.new_projects": privacy_new_projects,
    "logs.detail": logs_detail, "logs.keep": logs_keep, "logs.size": logs_size, "solver.tissue": solver_tissue,
    "solver.flow": solver_flow, "mesh.mesher": mesh_mesher,
}  # fmt: skip


@pytest.mark.parametrize("name", [name for name in SETTINGS if name not in IN_THE_WINDOW])
def test_TST_SET_130_a_setting_is_kept_has_its_effect_and_is_set_back(name, femur, tmp_path, command):
    standard = SETTINGS[name]["standard"]
    effect = EFFECTS[name](tmp_path, femur)
    value = next(effect)
    assert value != standard
    mx.settings[name] = value
    with pytest.raises(StopIteration):
        next(effect)

    own = {f"XDG_{one}_HOME": str(tmp_path / one.lower()) for one in ("CONFIG", "STATE", "CACHE")}
    kept = command("settings", "get", name, "--json", **own)  # another program
    assert kept.code == 0, kept.err
    assert json.dumps(kept.json["value"]) == json.dumps(value)
    assert command("settings", "reset", name, **own).code == 0
    assert mx.settings[name] == standard
