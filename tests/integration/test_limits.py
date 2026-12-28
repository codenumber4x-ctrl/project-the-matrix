"""What a run does when the computer is too small, when it is cancelled, and what it never does."""

import os
import re
import resource
import shutil
import signal
import subprocess
import sys
import time
from pathlib import Path

import matrix as mx
import pytest
from conftest import fingerprint

TOOLS = Path(os.environ["MATRIX_TOOLS"])


@pytest.fixture
def recorded_tools(tmp_path):
    """Stand-ins that only write their name to the file `started`, so a broken check cannot fill this computer."""
    for path in ("febio/bin/febio4", "ftetwild/bin/FloatTetwild_bin"):
        script = tmp_path / "tools" / path
        script.parent.mkdir(parents=True)
        script.write_text(f"#!/bin/sh\necho {script.name} >> '{tmp_path}/started'\nexit 1\n")
        script.chmod(0o755)
    return str(tmp_path / "tools")


def test_a_study_that_does_not_fit_is_refused(command, example, recorded_tools, tmp_path):
    """TST-RUN-101: a study that needs 10 times the memory is refused before start, with two ways forward."""
    has = os.sysconf("SC_PHYS_PAGES") * os.sysconf("SC_PAGE_SIZE")
    size = 0.6 * (16e9 / has) ** 0.25  # memory grows with the 4th power of 1 / size
    study = example("femur-stance", ("size: 6 mm", f"size: {size} mm"), ("max_change: 0.5 mm", "max_change: 0.1 mm"))
    begin = time.monotonic()
    told = command("run", study, "-o", "out", "--json", MATRIX_TOOLS=recorded_tools)
    print(told.json["text"], f"in {time.monotonic() - begin:.1f} s")
    assert told.code == 3 and told.json["code"] == "E-MEMORY"
    needed, found = map(float, re.findall(r"([\d.e+]+) GB", told.json["text"]))
    assert needed >= 10 * found and found == pytest.approx(has / 1e9, rel=0.01)
    first, second = told.json["fix"].split(", or ")
    assert "larger elements" in first and "cluster" in second
    assert not (tmp_path / "started").exists() and not (tmp_path / "out").exists()

    checked = command("check", study)
    assert checked.code == 3 and "GB of memory" in checked.out + checked.err


def on_small_disk(folder: Path, script: str, *words) -> None:
    """Runs a shell script that sees a very small disk at `folder`/disk. Nobody else sees it."""
    (folder / "disk").mkdir()
    start = f"mount -t tmpfs -o size=300k tmpfs '{folder}/disk' || exit 77\n"
    done = subprocess.run(["unshare", "-rm", "sh", "-c", start + script, "sh", *map(str, words)],
                          cwd=folder, capture_output=True, text=True, timeout=300)  # fmt: skip
    if done.returncode in (1, 77) and ("unshare" in done.stderr or "mount" in done.stderr):
        pytest.skip("This computer does not let a test make a small disk of its own")
    assert done.returncode == 0, done.stderr


def check_whole(folder: Path):
    """Every file that is there can be read to its end. The two logs of FEBio have no end that could be checked."""
    assert not (folder / "points.txt").exists() and not (folder / "elements.txt").exists()
    for path in folder.rglob("*"):
        assert ".part" not in path.name
        if path.suffix == ".msh":
            assert mx.check(path).problems == ()
        elif path.suffix in (".feb", ".vtu"):
            assert path.read_bytes().rstrip().endswith((b"</febio_spec>", b"</VTKFile>"))
        elif path.suffix == ".json":
            assert path.read_text().endswith("}\n")
        elif path.suffix == ".yaml":
            assert path.read_text().endswith("\n")


def test_a_full_disk(example, femur_mesh, tmp_path):
    """Part of TST-RUN-107: a run stops before it writes, names the space it needs, and works once there is space.

    It ends in place of waiting, because there is no job manager yet that could hold it.
    """
    study = example("femur-stance", ("steps: 5", "steps: 1"))
    run = f"'{sys.executable}' -m matrix run '{study}' -o disk/out --cores 1 --mesh '{femur_mesh.file}'"
    on_small_disk(tmp_path, f"""
        {run} > first.txt 2>&1; echo $? > first.code; ls disk > first.files
        mount -o remount,size=50m disk
        {run} > second.txt 2>&1; echo $? > second.code; cp -r disk/out after
    """)  # fmt: skip
    told = (tmp_path / "first.txt").read_text()
    print(told)
    assert (tmp_path / "first.code").read_text() == "1\n" and "E-DISK" in told and "Free space" in told
    assert (tmp_path / "first.files").read_text() == ""
    assert (tmp_path / "second.code").read_text() == "0\n", (tmp_path / "second.txt").read_text()
    needed = float(re.search(r"about ([\d.]+) MB", told)[1])
    used = sum(path.stat().st_size for path in (tmp_path / "after").iterdir()) / 1e6
    print(f"needed {needed} MB, used {used:.2f} MB")
    assert used <= needed


@pytest.mark.parametrize("tool", ["ftetwild/bin/FloatTetwild_bin", "febio/bin/febio4"])
def test_a_disk_that_fills_up_during_a_run(example, tool, tmp_path):
    """Part of TST-RUN-107: another program takes all space while a tool runs. No damaged file stays."""
    for name in ("ftetwild/bin/FloatTetwild_bin", "febio/bin/febio4"):
        script = tmp_path / "tools" / name
        script.parent.mkdir(parents=True)
        fill = f"cat /dev/zero > '{tmp_path}/disk/other' 2> /dev/null\n" if name == tool else ""
        script.write_text(f"#!/bin/sh\n{fill}exec '{TOOLS / name}' \"$@\"\n")
        script.chmod(0o755)
    study = example("femur-stance", ("steps: 5", "steps: 1"), ("size: 6 mm", "size: 20 mm"), ("max_change: 0.5 mm", "max_change: 2 mm"))
    on_small_disk(tmp_path, f"""
        mount -o remount,size=9m disk
        MATRIX_TOOLS='{tmp_path}/tools' '{sys.executable}' -m matrix run '{study}' -o disk/out > told.txt 2>&1
        echo $? > code; rm disk/other; cp -r disk/out after
    """)  # fmt: skip
    told = (tmp_path / "told.txt").read_text()
    print(told, sorted(path.name for path in (tmp_path / "after").iterdir()))
    assert (tmp_path / "code").read_text() == "1\n" and "E-DISK" in told and "Traceback" not in told
    assert "error.json" not in told  # that one could not be written either, but it is not the cause
    assert not (tmp_path / "after/summary.json").exists() and not (tmp_path / "after/result.vtu").exists()
    check_whole(tmp_path / "after")


def test_a_file_that_cannot_be_finished(example, femur_mesh, tmp_path):
    """Part of TST-RUN-107: the system stops each file at a size, so a run fails at one file after the other."""
    study = example("femur-stance", ("steps: 5", "steps: 1"))
    failed_at = set()
    for limit in (1_000, 1_500, 20_000, 60_000, 80_000, 110_000, 150_000):
        out = tmp_path / str(limit)
        done = subprocess.run(
            [sys.executable, "-m", "matrix", "run", study, "-o", out, "--mesh", femur_mesh.file, "--cores", "1"],
            capture_output=True, text=True, preexec_fn=lambda n=limit: resource.setrlimit(resource.RLIMIT_FSIZE, (n, n)),
        )  # fmt: skip
        assert done.returncode == 1 and "Traceback" not in done.stderr, done.stderr
        assert re.search(r"E-(DISK|RESULT)", done.stderr) and "error.json" not in done.stderr, done.stderr
        assert not (out / "summary.json").exists() and not (out / "result.vtu").exists()
        check_whole(out)
        failed_at.add(re.search(r"([\w]+\.\w+) (could not|is not)", done.stderr)[1])
    print(failed_at)
    assert failed_at >= {"study.yaml", "mesh.msh", "model.feb"} and failed_at & {"points.txt", "elements.txt"}


def test_cancel_during_a_step(example, femur_mesh, tmp_path):
    """Part of TST-RUN-104: Ctrl+C while FEBio solves. All our programs end within 10 s.

    The saved moments, which the plan also asks for, are opened in tests/integration/cancel.cpp.
    """
    study = example("femur-stance", ("steps: 5", "steps: 1000"))
    started = subprocess.Popen(
        [sys.executable, "-m", "matrix", "run", study, "-o", tmp_path / "out", "--mesh", femur_mesh.file],
        env=os.environ | {"MATRIX_TEST_RUN": str(tmp_path)}, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
        preexec_fn=lambda: signal.signal(signal.SIGINT, signal.default_int_handler),
    )  # fmt: skip

    def ours() -> list[str]:
        """All that this run started has its mark, whoever its parent is now."""
        found = []
        for process in Path("/proc").glob("[0-9]*"):
            try:
                if f"MATRIX_TEST_RUN={tmp_path}".encode() in (process / "environ").read_bytes().split(b"\0"):
                    found.append((process / "comm").read_text().strip())
            except OSError:
                continue  # ended meanwhile, or somebody else's
        return found

    log = tmp_path / "out/messages.txt"
    until = time.monotonic() + 60
    while not (log.is_file() and "beginning time step 3" in log.read_text()):
        assert started.poll() is None and time.monotonic() < until
        time.sleep(0.05)
    assert "febio4" in ours()
    begin = time.monotonic()
    started.send_signal(signal.SIGINT)
    while left := ours():
        started.poll()
        assert time.monotonic() - begin < 10, f"still there: {left}"
        time.sleep(0.02)
    print(f"all ended after {time.monotonic() - begin:.2f} s")
    assert started.wait(10) != 0


def test_no_connection_during_a_study(example, tmp_path):
    """TST-SEC-103: every network call of the program and of all it starts, during meshing and solving."""
    assert shutil.which("strace"), "strace is missing. Install it with your system's package manager"
    log = tmp_path / "calls.txt"
    record = ["strace", "-f", "-qq", "-e", "trace=connect,bind,listen,accept,accept4,sendto,sendmsg,sendmmsg", "-e", "signal=none", "-o", log]

    # First, that a connection would be seen, also one of a program that was started by another.
    dial = "import socket; socket.socket().connect_ex(('127.0.0.1', 9))"
    subprocess.run([*record, "sh", "-c", f'"{sys.executable}" -c "{dial}"; true'], check=True)
    assert "sin_port=htons(9)" in log.read_text()

    study = example("femur-stance", ("steps: 5", "steps: 1"), ("size: 6 mm", "size: 20 mm"), ("max_change: 0.5 mm", "max_change: 2 mm"))
    subprocess.run([*record, sys.executable, "-m", "matrix", "run", study, "-o", tmp_path / "out"], check=True, stdout=subprocess.DEVNULL)
    assert (tmp_path / "out/summary.json").is_file()
    calls = [line for line in log.read_text().splitlines() if "(" in line]
    assert calls == []


def test_the_same_mesh_twice(example, femur_mesh, tmp_path):
    """Part of TST-MESH-105: fTetWild shuffles with random numbers of the computer, so no mesh can be made twice.

    A run that is given the stored mesh uses exactly that one, and says so. Nothing chooses it by itself yet.
    """
    study = example("femur-stance", ("steps: 5", "steps: 1"))
    first = mx.run(study, tmp_path / "first", mesh=femur_mesh.file)
    second = mx.run(study, tmp_path / "second", mesh=first.folder / "mesh.msh")
    assert fingerprint(first.folder / "mesh.msh") == fingerprint(second.folder / "mesh.msh")
    assert second.summary["outputs_sha256"]["mesh.msh"] == first.summary["outputs_sha256"]["mesh.msh"]
    assert second.summary["inputs_sha256"]["first/mesh.msh"] == fingerprint(first.folder / "mesh.msh")
    assert "mesh.file" in (second.folder / "settings.yaml").read_text().split("from_command")[1]
