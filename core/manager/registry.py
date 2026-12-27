"""Finds the outside tools and the real shapes on this computer."""

import os
import subprocess
from dataclasses import dataclass
from pathlib import Path

from matrix import _core
from matrix.errors import MatrixError

# tool: its program, what it does, and the command that gets it
TOOLS = {
    "ftetwild": ("FloatTetwild_bin", "makes meshes", "pixi run -e tools ftetwild"),
    "febio": ("febio4", "solves soft tissue and bone", "pixi run -e tools febio"),
}
SHAPES = {
    "bodyparts3d": ("real bones and muscles, for the examples", "bash packaging/anatomy/fetch_bodyparts3d.sh"),
    "z-anatomy": ("our stand-in body", "bash packaging/anatomy/fetch_z_anatomy.sh"),
}


@dataclass(frozen=True)
class ToolState:
    name: str
    state: str  # installed, missing, or broken
    needed: bool
    version: str
    path: str
    does: str
    get: str  # the command that gets it


def tool_version(tool: str) -> str:
    """The exact source it was built from. "unknown" for a user's own copy."""
    program = _core.find_tool(tool, TOOLS[tool][0])
    note = program.parent.parent / "commit"
    return note.read_text().strip() if note.is_file() else "unknown"


def anatomy_folder() -> Path:
    """$MATRIX_ANATOMY, or .anatomy in this folder or one above it."""
    if chosen := os.environ.get("MATRIX_ANATOMY"):
        return Path(chosen).absolute()
    here = Path.cwd()
    return next((up / ".anatomy" for up in (here, *here.parents) if (up / ".anatomy").is_dir()), here / ".anatomy")


def list_tools() -> list[ToolState]:
    found = []
    for name, (program, does, get) in TOOLS.items():
        try:
            path = _core.find_tool(name, program)
        except MatrixError:
            found.append(ToolState(name, "missing", True, "", "", does, get))
            continue
        state = "installed" if starts(path) else "broken"
        found.append(ToolState(name, state, True, tool_version(name), str(path), does, get))
    return found


def starts(program: Path) -> bool:
    """A program whose libraries are gone ends with 127 before it does anything."""
    try:
        code = subprocess.run([program, "--help"], stdin=subprocess.DEVNULL, capture_output=True, timeout=20).returncode
    except (OSError, subprocess.TimeoutExpired):
        return False
    return code >= 0 and code not in (126, 127)


def check_computer() -> list[ToolState]:
    """Tools and shapes, with the command that gets each missing one."""
    folder = anatomy_folder()
    shapes = [
        ToolState(name, "installed" if any((folder / name).glob("*")) else "missing", False, "",
                  str(folder / name), does, get)
        for name, (does, get) in SHAPES.items()
    ]  # fmt: skip
    return list_tools() + shapes
