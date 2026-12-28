"""The outside tools and the real shapes on this computer. The C++ part looks, see CheckComputer."""

from dataclasses import dataclass

from matrix import _core


@dataclass(frozen=True)
class ToolState:
    name: str
    state: str  # installed, missing, or broken
    needed: bool  # by every study
    version: str
    path: str
    does: str
    get: str  # the command that gets it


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
