"""TST-TOOL-130: our own parts know jobs, such as solver, and never the name of a tool that does one."""

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tests"))
from check_plan import TOOLS, tracked  # noqa: E402

OURS = ("apps/", "core/", "engine/", "python/", "adapters/contract/", "adapters/commands/", "adapters/catalogue/")

# Where a name may stand, and why. ParaView is not looked for, because the window is built with it (0006).
ALLOWED = {
    "core/settings/settings.cpp": ({"febio"}, "the standard value of a setting"),
    "core/geometry/formats/": ({"febio", "gmsh"}, "kinds of files"),
    "core/geometry/export/": ({"febio", "gmsh"}, "kinds of files"),
    "core/geometry/mesh/store.": ({"gmsh"}, "a kind of file"),
    "core/geometry/shapes.hpp": ({"gmsh"}, "a kind of file"),
    "core/geometry/single_file.cpp": ({"gmsh"}, "a kind of file"),
    "adapters/commands/inputs.cpp": ({"gmsh"}, "a kind of file"),
    "apps/cli/main.py": ({"gmsh"}, "a kind of file"),
}


def found_names() -> dict[str, set[str]]:
    """Also in comments and messages, for these grow old when a tool is swapped."""
    name = re.compile("(?<!std::)(?<!<)(" + "|".join([*TOOLS, "tetwild"]) + ")", re.IGNORECASE)  # not std::chrono
    found = {}
    for path in tracked():
        place = path.relative_to(ROOT).as_posix()
        if place.startswith(OURS) and path.suffix in (".cpp", ".hpp", ".py", ".proto", ".txt"):
            if names := {hit.lower() for hit in name.findall(path.read_text("utf-8"))}:
                found[place] = names
    return found


def test_no_tool_is_named_outside_its_folder():
    used, wrong = set(), {}
    for place, names in found_names().items():
        for start, (allowed, _) in ALLOWED.items():
            if place.startswith(start):
                names = names - allowed
                used.add(start)
        if names:
            wrong[place] = names
    assert not wrong
    assert used == ALLOWED.keys(), "these places name no tool any more, so take them out of the list"


def test_the_search_finds_a_name():
    """Else the test above would pass without looking."""
    assert "febio" in found_names()["core/settings/settings.cpp"]
