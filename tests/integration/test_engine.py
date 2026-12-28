"""The engine is a process of its own. Runs go on without their window, and wait for each other."""

import os
import signal
import stat
import subprocess
import sys
import time
from pathlib import Path

import matrix as mx
import pytest

from matrix import _core
from matrix.study import check

engine = _core.engine
QUICK = (("size: 6 mm", "size: 20 mm"), ("max_change: 0.5 mm", "max_change: 2 mm"))
LONG = (("steps: 5", "steps: 150"),)


def engines(folder: Path) -> list[int]:
    found = []
    for process in Path("/proc").glob("[0-9]*"):
        try:
            words = (process / "cmdline").read_text().split("\0")
        except OSError:
            continue  # ended meanwhile
        if "matrix.engine.service" in words and any(word.startswith(str(folder)) for word in words):
            found.append(int(process.name))
    return found


def wait_until(done, seconds: float = 30):
    until = time.monotonic() + seconds
    while not done():
        assert time.monotonic() < until, "too slow"
        time.sleep(0.05)


def programs_in(folder: Path) -> int:
    count = 0
    for process in Path("/proc").glob("[0-9]*"):
        try:
            count += os.readlink(process / "cwd").startswith(str(folder))
        except OSError:
            continue
    return count


@pytest.fixture
def place(tmp_path_factory, monkeypatch):
    """The folder of an engine that only this test uses."""
    folder = tmp_path_factory.mktemp("e")
    monkeypatch.setenv("MATRIX_ENGINE_FOLDER", str(folder))
    monkeypatch.setenv("MATRIX_ENGINE_IDLE_S", "60")
    yield folder
    for process in engines(folder):
        os.kill(process, signal.SIGTERM)
    wait_until(lambda: not engines(folder))


@pytest.fixture
def told():
    lines = []

    def tell(step, share, text):
        lines.append((step, share, text))

    tell.lines = lines
    return tell


def solver_works(folder: Path) -> bool:
    log = folder / "messages.txt"
    return log.is_file() and "time step 2 " in log.read_text()


def test_a_run_goes_on_when_its_window_closes_and_is_watched_again(place, example, femur_mesh, tmp_path, told):
    study, out = example("femur-stance"), tmp_path / "out"
    start = f"from matrix import _core; _core.engine.start_run({str(study)!r}, {str(out)!r}, mesh={femur_mesh.file!r})"
    subprocess.run([sys.executable, "-c", start], check=True, cwd="/", timeout=60)  # and this program is gone
    assert engine.watch_run(out, told)["state"] == "ok"
    assert (out / "result.vtu").is_file()
    steps = [step for step, _, _ in told.lines]
    assert steps == sorted(steps, key=["mesh", "fibres", "solve", "save"].index)
    shares = [share for _, share, _ in told.lines]
    assert shares == sorted(shares) and shares[-1] == 1
    assert "converged at time" in "".join(text for _, _, text in told.lines)

    first, told.lines[:] = list(told.lines), []
    for process in engines(place):  # also when the engine is long gone
        os.kill(process, signal.SIGTERM)
    wait_until(lambda: not engines(place))
    assert engine.watch_run(out, told)["state"] == "ok"
    assert told.lines == first
    assert not engines(place)  # reading an old run starts none


def test_one_run_at_a_time(place, example, femur_mesh, tmp_path, told):
    long, quick = example("femur-stance", *LONG), example("biceps-contraction", ("size: 5 mm", "size: 12 mm"))
    engine.start_run(long, tmp_path / "a", mesh=femur_mesh.file)
    assert engine.start_run(quick, tmp_path / "b")["state"] == "waiting"
    wait_until(lambda: solver_works(tmp_path / "a"))
    assert engine.read_run(tmp_path / "b")["state"] == "waiting" and not (tmp_path / "b/mesh.msh").exists()
    assert {run["study"]: run["state"] for run in engine.list_runs()} == {"femur-stance": "running", "biceps-contraction": "waiting"}
    engine.stop_run(tmp_path / "a")
    assert engine.watch_run(tmp_path / "b", told)["state"] == "ok"
    assert told.lines[0][0] == "wait" and "Waiting" in told.lines[0][2]


def test_stop_ends_all_programs(place, example, femur_mesh, tmp_path):
    """Part of TST-RUN-104: ours end within 10 s. There are no saved moments yet."""
    roundabout = f"{tmp_path}/../{tmp_path.name}/out/"  # the same folder in other words
    engine.start_run(example("femur-stance", *LONG), roundabout, mesh=femur_mesh.file)
    wait_until(lambda: solver_works(tmp_path / "out"))
    assert programs_in(tmp_path / "out") == 1
    start = time.monotonic()
    assert engine.stop_run(tmp_path / "out")["state"] == "stopped"
    assert time.monotonic() - start < 10 and programs_in(tmp_path / "out") == 0
    assert engine.read_run(tmp_path / "out")["state"] == "stopped"


def test_a_crash_of_the_engine_is_reported(place, example, femur_mesh, tmp_path):
    study = example("femur-stance", *LONG)
    before = study.read_bytes()
    engine.start_run(study, tmp_path / "out", mesh=femur_mesh.file)
    wait_until(lambda: solver_works(tmp_path / "out"))
    seen = []

    def crash(step, share, text):
        if step == "solve" and not seen:
            seen.extend(engines(place))
            os.kill(seen[0], signal.SIGKILL)

    run = engine.watch_run(tmp_path / "out", crash)
    assert run["state"] == "failed" and run["code"] == "E-ENGINE" and "stopped before the run ended" in run["text"]
    wait_until(lambda: programs_in(tmp_path / "out") == 0, 10)  # the solver does not go on alone
    assert engine.read_run(tmp_path / "out")["state"] == "failed" and study.read_bytes() == before
    engine.start_run(example("femur-stance"), tmp_path / "next", mesh=femur_mesh.file)  # a new one takes its place
    assert engine.watch_run(tmp_path / "next", lambda *_: None)["state"] == "ok"


def test_a_killed_solver_fails_only_its_run(place, example, stand_in, femur_mesh, tmp_path, monkeypatch):
    """Part of TST-RUN-106: the solver is killed, and the engine answers. Continuing comes later."""
    monkeypatch.setenv("MATRIX_TOOLS", str(stand_in("febio", "febio4", "kill -9 $$")))
    engine.start_run(example("femur-stance"), tmp_path / "out", mesh=femur_mesh.file)
    run = engine.watch_run(tmp_path / "out", lambda *_: None)
    assert run["state"] == "failed" and run["code"] == "E-TOOL"
    assert [one["state"] for one in engine.list_runs()] == ["failed"]


def test_an_engine_that_cannot_start_says_why(place, example, tmp_path, monkeypatch):
    monkeypatch.setenv("MATRIX_PYTHON", "/bin/false")
    with pytest.raises(mx.MatrixError) as error:
        engine.start_run(example("femur-stance"), tmp_path / "out")
    assert error.value.code == "E-ENGINE" and "engine.log" in error.value.fix
    monkeypatch.setenv("MATRIX_PYTHON", "/no/such/program")
    with pytest.raises(mx.MatrixError) as error:
        engine.start_run(example("femur-stance"), tmp_path / "out")
    assert error.value.code == "E-ENGINE" and "/no/such/program" in error.value.text


def test_only_this_user_can_reach_the_engine(place, example):
    """Part of TST-SEC-103: no network connection of the engine. A whole study is not followed here."""
    assert engine.check_study(example("femur-stance")) == []
    (address,) = place.glob("*.sock")
    assert stat.S_IMODE(address.stat().st_mode) & 0o077 == 0
    (process,) = engines(place)
    sockets = {os.readlink(link) for link in Path(f"/proc/{process}/fd").iterdir() if link.is_symlink()}
    assert any("socket:" in one for one in sockets)
    tables = [Path(f"/proc/{process}/net") / name for name in ("tcp", "tcp6", "udp", "udp6")]
    assert tables[0].is_file()
    for table in filter(Path.is_file, tables):  # a computer without IPv6 lacks two of them
        for line in table.read_text().splitlines()[1:]:
            assert f"socket:[{line.split()[9]}]" not in sockets
    place.chmod(0o755)
    with pytest.raises(mx.MatrixError) as error:
        engine.list_runs()
    assert error.value.code == "E-ENGINE" and "Other users" in error.value.text
    place.chmod(0o700)


def test_the_engine_ends_when_nobody_needs_it(place, example, monkeypatch):
    monkeypatch.setenv("MATRIX_ENGINE_IDLE_S", "1")
    assert engine.check_study(example("femur-stance")) == []
    assert len(engines(place)) == 1
    wait_until(lambda: not engines(place), 10)
    assert engine.check_study(example("femur-stance")) == []  # and is there again when somebody asks


def test_two_programs_share_one_engine(place, example):
    ask = f"from matrix import _core; assert _core.engine.check_study({str(example('femur-stance'))!r}) == []"
    asking = [subprocess.Popen([sys.executable, "-c", ask]) for _ in range(3)]
    assert [one.wait(60) for one in asking] == [0, 0, 0]
    assert len(engines(place)) == 1


def test_a_socket_that_was_left_behind_does_no_harm(place, example):
    engine.check_study(example("femur-stance"))
    (address,) = place.glob("*.sock")
    for process in engines(place):
        os.kill(process, signal.SIGKILL)
    wait_until(lambda: not engines(place))
    assert address.exists()
    assert engine.check_study(example("femur-stance")) == []


def test_the_engine_and_python_check_alike(place, example):
    wrong = example("femur-stance", ("size: 6 mm", "size: 6"), ("where: hip", "where: hop"))
    found = [(one["line"], one["field"], one["code"], one["text"], one["fix"], one["level"]) for one in engine.check_study(wrong)]
    assert found == [(p.line, p.field, p.code, p.text, p.fix, p.level) for p in check(wrong)] and len(found) == 2


def test_the_engine_ignores_the_current_folder(place, example, tmp_path, monkeypatch):
    """A folder may come from someone else, and hold files with the names of our own."""
    (tmp_path / "matrix").mkdir()
    for name in ("matrix/__init__.py", "grpc.py", "signal.py"):
        (tmp_path / name).write_text(f"open({str(tmp_path / 'started')!r}, 'w')")
    monkeypatch.chdir(tmp_path)
    monkeypatch.setenv("PYTHONPATH", str(tmp_path))
    study = example("femur-stance")
    assert engine.check_study(study.name) == []  # a path from here, though the engine is elsewhere
    assert not (tmp_path / "started").exists()
