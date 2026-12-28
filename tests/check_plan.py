#!/usr/bin/env python3
"""Finds places where the code has left the plan and its decisions.

    python3 tests/check_plan.py

Stops with code 1 and names the decision for each. A known difference stands in KNOWN with the reason and what
ends it. When it is gone, its line must go too, so the list only gets shorter. Needs only Python. What a program
cannot judge is checked by reading, see .claude/skills/check-plan/SKILL.md.
"""

import re
import subprocess
import sys
from collections.abc import Iterator
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DECISIONS = ROOT / "docs/decisions"
Finding = tuple[str, str]  # place, what is wrong

# Tools that do a job in the platform, each only inside its own folder of adapters/ (decision 0005)
TOOLS = ["febio", "ftetwild", "openfoam", "chrono", "kratos", "moose", "mitsuba", "pffdtd", "pyroomacoustics",
         "gmsh", "netgen", "sundials", "fenicsx", "mfem", "precice"]
# Programs under the GPL are started, never linked (decision 0011)
GPL = ["gmsh", "openfoam", "blender"]
# Tools the owner decided against, or that no decision names
NOT_CHOSEN = ["cycles", "mujoco", "unreal", "godot", "qtwebengine", "electron"]

KNOWN = {
    "language engine/jobs.py": "Moves to C++ now",
    "language engine/service.py": "Moves to C++ now",
    "language engine/study/file.py": "Moves to C++ now",
    "language engine/study/study.py": "Moves to C++ now",
    "language core/manager/registry.py": "Moves to C++ with the engine",
    "language devices/actuators/muscle.py": "Moves to C++ after the engine",
    "tool core/settings/settings.cpp": "The standard solver of new projects is a setting",
    "tool core/manager/registry.py": "Goes with the interface for solvers and meshers",
    "tool core/validation/schema.cpp": "Goes with the interface for solvers and meshers",
    "tool core/validation/study.hpp": "Goes with the interface for solvers and meshers",
    "tool engine/study/check.cpp": "Goes with the interface for solvers and meshers",
    "tool engine/study/study.py": "Goes with the interface for solvers and meshers",
}


def tracked() -> list[Path]:
    listed = subprocess.run(["git", "ls-files", "-co", "--exclude-standard"], cwd=ROOT, text=True, capture_output=True, check=True)
    return [ROOT / line for line in listed.stdout.splitlines() if (ROOT / line).is_file()]


def name_of(path: Path) -> str:
    return path.relative_to(ROOT).as_posix()


def program_is_cpp(files: list[Path]) -> Iterator[Finding]:
    """0010 and 0027. Python may run inside a tool, or be the command line."""
    for path in files:
        name = name_of(path)
        if path.suffix != ".py" or not name.startswith(("apps/desktop/", "core/", "engine/", "devices/", "adapters/")):
            continue
        if name.startswith("adapters/"):
            text = path.read_text("utf-8")
            if "Runs inside" in text or "inside ParaView" in text or "inside Blender" in text or "inside pvpython" in text:
                continue
            yield f"language {name}", "Python in an adapter must run inside the tool, and say 'Runs inside' at its top (0027)"
        else:
            yield f"language {name}", "This part of the program is C++ (0027)"
    if "set(CMAKE_CXX_STANDARD 20)" not in (ROOT / "CMakeLists.txt").read_text("utf-8"):
        yield "language CMakeLists.txt", "The program is C++20 (0010)"


def tools_stay_in_adapters(files: list[Path]) -> Iterator[Finding]:
    """0005. Our own parts know jobs, not names of tools. Only names used as values count, not comments."""
    named = re.compile(rf"""["'](?:{'|'.join(TOOLS)})["']|(?<!std::)\b(?:{'|'.join(TOOLS)})::""")
    for path in files:
        name = name_of(path)
        if path.suffix in {".cpp", ".hpp", ".py"} and name.startswith(("apps/", "core/", "engine/", "devices/", "results/")):
            text = re.sub(r"//[^\n]*", "", path.read_text("utf-8"))
            if found := sorted({hit.strip("\"':") for hit in named.findall(text)}):
                yield f"tool {name}", f"Names {', '.join(found)} outside adapters/ (0005)"


def only_chosen_tools(files: list[Path]) -> Iterator[Finding]:
    register = (ROOT / "docs/tools/software-register.md").read_text("utf-8").lower()
    for folder in sorted({name_of(p).split("/")[1] for p in files if re.match(r"adapters/[^/]+/", name_of(p))}):
        if folder not in {"contract", "commands", "catalogue"} and folder.replace("opencascade", "open cascade") not in register:
            yield f"register adapters/{folder}", "This tool is not in docs/tools/software-register.md"
    refused = re.compile(rf"\b(?:{'|'.join(NOT_CHOSEN)})\b", re.I)
    for path in files:
        name = name_of(path)
        if name == "pixi.toml" or (path.name == "CMakeLists.txt") or re.match(r"(adapters|apps|core|engine)/.*\.(cpp|hpp|py)$", name):
            if found := refused.search(path.read_text("utf-8")):
                yield f"chosen {name}", f"{found[0]} is not a tool we chose. See docs/decisions"


def gpl_is_not_linked(files: list[Path]) -> Iterator[Finding]:
    for path in files:
        if path.name == "CMakeLists.txt":
            for links in re.findall(r"target_link_libraries\([^)]*\)", path.read_text("utf-8")):
                for tool in GPL:
                    if tool in links.lower():
                        yield f"gpl {name_of(path)}", f"{tool} is under the GPL and runs as a separate program (0011)"


def dependencies_are_unchanged(files: list[Path]) -> Iterator[Finding]:
    """0022"""
    for path in files:
        name = name_of(path)
        if path.suffix in {".patch", ".diff"}:
            yield f"patch {name}", "The source of a dependency is never changed (0022)"
        elif name.startswith("packaging/") and re.search(r"^\s*(?:git apply|patch)\s", path.read_text("utf-8", "ignore"), re.M):
            yield f"patch {name}", "The source of a dependency is never changed (0022)"


def no_shapes_in_the_repository(files: list[Path]) -> Iterator[Finding]:
    """0003 and 0020. Anatomy has its own licence, and we make no shapes."""
    for path in files:
        if path.suffix.lower() in {".stl", ".obj", ".ply", ".msh", ".vtu", ".vtp", ".blend", ".step", ".stp", ".glb", ".usd", ".usdc"}:
            yield f"shape {name_of(path)}", "Shapes and meshes stay outside the repository (0003, 0020)"


def commands_are_planned(files: list[Path]) -> Iterator[Finding]:
    listed = set(re.findall(r"[A-Z][A-Za-z]+", " ".join(
        line.split("|")[0] for line in (ROOT / "docs/modules/source/commands.yaml").read_text("utf-8").splitlines() if line.strip().startswith("- \""))))
    for path in files:
        if path.suffix == ".cpp" and name_of(path).startswith(("adapters/", "core/", "engine/")):
            for command in re.findall(r"add_command\(\s*\{\s*\.name = \"(\w+)\"", path.read_text("utf-8")):
                if command not in listed:
                    yield f"command {command}", f"In {name_of(path)}, but not in docs/modules/source/commands.yaml"


def records_are_in_order(_: list[Path]) -> Iterator[Finding]:
    index = (DECISIONS / "index.md").read_text("utf-8")
    for page in sorted(DECISIONS.glob("0*.md")):
        text = page.read_text("utf-8")
        status = re.search(r"\*\*Status:\*\* (accepted|proposed|tentative|rejected)", text)
        row = re.search(rf"\| \[[^\]]+\]\({re.escape(page.name)}\) \| (\w+)", index)
        if not status:
            yield f"record {page.name}", "Has no status"
        elif not row or row[1] != status[1]:
            yield f"record {page.name}", f"Is {status[1]}, but the index says {row[1] if row else 'nothing'}"


CHECKS = [program_is_cpp, tools_stay_in_adapters, only_chosen_tools, gpl_is_not_linked, dependencies_are_unchanged,
          no_shapes_in_the_repository, commands_are_planned, records_are_in_order]


def main() -> int:
    files = tracked()
    found = dict(finding for check in CHECKS for finding in check(files))
    new = {place: text for place, text in found.items() if place not in KNOWN}
    gone = [place for place in KNOWN if place not in found]
    for place, text in new.items():
        print(f"{place}: {text}", file=sys.stderr)
    for place in gone:
        print(f"{place}: is as planned now. Take it out of KNOWN in tests/check_plan.py", file=sys.stderr)
    print(f"{len(CHECKS)} checks, {len(new)} new differences from the plan, {len(found) - len(new)} known ones")
    return 1 if new or gone else 0


if __name__ == "__main__":
    sys.exit(main())
