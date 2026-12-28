"""Finds the outside tools and the real shapes on this computer. The C++ part looks, see CheckComputer."""

from dataclasses import dataclass
from pathlib import Path

from matrix import _core

# The tools that every study needs, and their programs
TOOLS = {"ftetwild": "FloatTetwild_bin", "febio": "febio4"}
SHAPES = _core.shape_sets()  # name: what it is, and the command that gets it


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
    program = _core.find_tool(tool, TOOLS[tool])
    note = program.parent.parent / "commit"
    return note.read_text().strip() if note.is_file() else "unknown"


def anatomy_folder() -> Path:
    """$MATRIX_ANATOMY, or .anatomy in this folder or one above it."""
    return _core.anatomy_folder()


def list_tools() -> list[ToolState]:
    """Those that every study needs."""
    return [one for one in check_computer() if one.needed]


def check_computer() -> list[ToolState]:
    """Tools and shapes, with the command that gets each missing one."""
    found, _ = _core.Session("python").execute("CheckComputer")
    return [
        ToolState(
            name=one["name"], state="installed" if one["state"] == "own" else one["state"], needed=one.get("needed", False),
            version=one.get("version", ""), path=one["path"], does=one["does"], get=one["get"],
        )
        for one in found["tools"] + found["shapes"]
    ]  # fmt: skip
