"""The same work done in several ways, to see that they act as one.

Write the work as a list of `Step`, do it in each way of `WAYS`, and compare what `read_project` finds in the
folders, and the answers. test_same_everywhere.py shows how.
"""

import json
import os
import shutil
import subprocess
import sys
from collections.abc import Callable, Iterable
from dataclasses import dataclass
from pathlib import Path
from typing import Any

import pytest
import yaml
from conftest import fingerprint

CONSOLE = os.environ.get("MATRIX_CONSOLE_PROGRAM")  # types lines in the Python panel of the window
LONGEST = 300  # seconds
CHANCE = ("points", "elements", "worst_shape", "worst_element", "volume_m3", "volume_change", "largest_move_m",
          "tries", "fingerprint")  # fmt: skip  # of a mesh of fTetWild, which is another one each time
MOMENT = ("finished", "seconds", "computer")  # of a run


@dataclass(frozen=True)
class Step:
    words: tuple | None  # matrix WORDS. None where the command line has nothing to do
    python: str
    window: tuple[str, dict] | str  # a command as the history of the window shows it, or another line
    keep: str = ""  # keeps the answer under this name
    part: str = ""  # only this part of the answer. The line for Python gives just that part


def as_line(step: Step) -> str:
    if isinstance(step.window, str):
        return step.window
    name, inputs = step.window
    line = f"project.execute({name!r}, {inputs!r})"
    return f"{line}[0][{step.part!r}]" if step.part else f"{line}[0]"


def as_script(lines: Iterable[tuple[str, str]], answers: Path) -> str:
    kept = [f"answers[{name!r}] = {line}" if name else line for name, line in lines]
    last = f"import json; _ = open({str(answers)!r}, 'w').write(json.dumps(answers))"
    return "\n".join(["import matrix as mx", "answers = {}", *kept, last]) + "\n"


def run_script(program: list, script: str, folder: Path, answers: Path) -> dict:
    file = folder / "lines.py"
    file.write_text(script, "utf-8")
    done = subprocess.run([*map(str, program), str(file)], cwd=folder, capture_output=True, text=True, timeout=LONGEST)
    assert done.returncode == 0, done.stdout + done.stderr
    return json.loads(answers.read_text("utf-8"))


def part_of(answer: dict | list, part: str) -> Any:
    if isinstance(answer, list):  # `matrix check` gives the list of mistakes alone
        return answer
    return answer[part] if part else {name: one for name, one in answer.items() if name != "notes"}


def by_command_line(steps: list[Step], folder: Path, command: Callable) -> dict:
    answers = {}
    for step in steps:
        if step.words is None:
            continue
        project = next(folder.glob("*.matrix"), folder)
        done = command(*step.words, *(["--json"] if step.keep else []), folder=project)
        assert done.code == 0, f"matrix {step.words}: {done.out}{done.err}"
        if step.keep:
            answers[step.keep] = part_of(done.json, step.part)
    return answers


def by_python(steps: list[Step], folder: Path, command: Callable) -> dict:
    lines = [(step.keep, step.python) for step in steps]
    return run_script([sys.executable], as_script(lines, folder / "answers.json"), folder, folder / "answers.json")


def by_console(steps: list[Step], folder: Path, command: Callable) -> dict:
    """The lines are typed one after the other in the Python panel of the real window."""
    if not CONSOLE:
        pytest.skip("Only with the window: pixi run -e window test-window")
    screen = [shutil.which("xvfb-run"), "-a", "-s", "-screen 0 1600x1000x24"]
    lines = [(step.keep, as_line(step)) for step in steps]
    return run_script([*screen, CONSOLE], as_script(lines, folder / "answers.json"), folder, folder / "answers.json")


WAYS = {"command line": by_command_line, "Python": by_python, "console of the window": by_console}


def read_project(folder: Path, meshed_here: tuple[str, ...] = ()) -> dict[str, Any]:
    """All that must not depend on the way. Of the meshes in `meshed_here`, what differs from mesh to mesh is left out, and of the
    history the saving, which the command line does by itself."""
    project = yaml.safe_load((folder / "project.yaml").read_text("utf-8"))
    for item in project["items"]:
        if item["name"] in meshed_here:
            item.pop("file")
            item["settings"] = {name: one for name, one in item["settings"].items() if name not in CHANCE}
    texts = {str(file.relative_to(folder)): file.read_text("utf-8")
             for part in ("studies", "materials", "geometry", "regions") for file in sorted((folder / part).glob("*"))}  # fmt: skip
    history = [json.loads(line) for line in (folder / "history.jsonl").read_text("utf-8").splitlines()]
    names = [one.get("command") or next(iter(one)) for one in history]  # or undo, redo, and save
    runs = {run.name: read_run(run) for run in sorted((folder / "runs").glob("*"))}
    return {"project": project, "texts": texts, "history": [name for name in names if name != "save"], "runs": runs}


def read_run(folder: Path) -> dict[str, Any]:
    summary = json.loads((folder / "summary.json").read_text("utf-8"))
    return {
        "settings": yaml.safe_load((folder / "settings.yaml").read_text("utf-8")),
        "solver input": fingerprint(folder / "model.feb"),
        "result": fingerprint(folder / "result.vtu"),
        "summary": {name: one for name, one in summary.items() if name not in MOMENT},
    }
