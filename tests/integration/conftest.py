"""Real shapes and small meshes for the tests. They are made from downloaded anatomy, and never stored."""

import hashlib
import json
import os
import signal
import subprocess
import sys
import time
from pathlib import Path
from types import SimpleNamespace

import pytest

ROOT = Path(__file__).resolve().parents[2]
os.environ["MATRIX_ANATOMY"] = os.environ.get("MATRIX_ANATOMY") or str(ROOT / ".anatomy")
os.environ["MATRIX_TOOLS"] = os.environ.get("MATRIX_TOOLS") or str(ROOT / ".tools")

import matrix as mx  # noqa: E402

BODY_PARTS = Path(os.environ["MATRIX_ANATOMY"]) / "bodyparts3d/obj"


def fingerprint(path) -> str:
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def body_part(name: str) -> Path:
    path = BODY_PARTS / f"{name}.obj"
    assert path.is_file(), f"{path} is missing. Run: bash packaging/anatomy/fetch_bodyparts3d.sh"
    return path


@pytest.fixture(scope="session")
def femur() -> Path:
    return body_part("FJ3365")


@pytest.fixture(scope="session")
def biceps() -> Path:
    return body_part("FJ1478")


@pytest.fixture(scope="session")
def femur_mesh(femur, tmp_path_factory):
    """One coarse mesh for many tests, because each new mesh is a little different."""
    return mx.mesh(femur, tmp_path_factory.mktemp("mesh") / "femur.msh", unit="mm", size="20 mm", max_change="2 mm")


@pytest.fixture
def damaged(tmp_path):
    """A copy of a shape whose list of triangles was changed."""

    def write(source: Path, change) -> Path:
        lines = source.read_text().splitlines()
        triangles = [line for line in lines if line.startswith("f ")]
        path = tmp_path / "shapes" / source.name  # away from the results, as a run asks for
        path.parent.mkdir(exist_ok=True)
        path.write_text("\n".join([line for line in lines if not line.startswith("f ")] + change(triangles)) + "\n")
        return path

    return write


@pytest.fixture
def stand_in(tmp_path):
    """Puts a small script in the place of a tool. Gives the folder for MATRIX_TOOLS."""

    def write(tool: str, program: str, script: str) -> Path:
        path = tmp_path / "tools" / tool / "bin" / program
        path.parent.mkdir(parents=True)
        path.write_text(f"#!/bin/sh\n{script}\n")
        path.chmod(0o755)
        return tmp_path / "tools"

    return write


@pytest.fixture
def example(tmp_path):
    """An example study with some of its text replaced, written to a folder of its own."""

    def write(name: str, *changes: tuple[str, str]) -> Path:
        text = (ROOT / "examples" / f"{name}.yaml").read_text("utf-8")
        for old, new in changes:
            assert old in text, old
            text = text.replace(old, new)
        path = tmp_path / f"{name}.yaml"
        path.write_text(text, "utf-8")
        return path

    return write


@pytest.fixture
def command(tmp_path):
    """Runs `matrix ...` as its own program, in a folder outside the repository, and without a screen."""
    own = {"DISPLAY": "", "WAYLAND_DISPLAY": ""}
    own |= {f"XDG_{name}_HOME": str(tmp_path / f"own-{name.lower()}") for name in ("CONFIG", "STATE")}

    def run(*words, folder=tmp_path, typed="", **environment) -> SimpleNamespace:
        done = subprocess.run(
            [sys.executable, "-m", "matrix", *map(str, words)],
            cwd=folder, env=os.environ | own | environment, input=typed, capture_output=True, text=True, timeout=300,
        )  # fmt: skip
        answer = json.loads(done.stdout, parse_constant=pytest.fail) if "--json" in words and done.stdout else None
        return SimpleNamespace(code=done.returncode, out=done.stdout, err=done.stderr, json=answer)

    return run


def engines(folder: Path) -> list[int]:
    found = []
    for process in Path("/proc").glob("[0-9]*"):
        try:
            words = (process / "cmdline").read_text().split("\0")
        except OSError:
            continue  # ended meanwhile
        if words[0].endswith("matrix-engine") and any(word.startswith(str(folder)) for word in words):
            found.append(int(process.name))
    return found


def wait_until(done, seconds: float = 30):
    until = time.monotonic() + seconds
    while not done():
        assert time.monotonic() < until, "too slow"
        time.sleep(0.05)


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
