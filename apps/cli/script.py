"""Scripts and the console: import matrix as mx, with the open project as `project`."""

import code
import os
import runpy
import sys
from pathlib import Path

from matrix import _core
from matrix.cli.send import project_folder
from matrix.errors import MatrixError


def do_python(file: str | None, arguments: list[str]) -> None:
    """Runs a script, or opens a console, with the project of the current folder."""
    if file:
        check_trust(Path(file))
    names = with_project()
    if file:
        sys.argv = [file, *arguments]
        runpy.run_path(file, names, run_name="__main__")
        return
    has = "project, " if names["project"] else ""
    code.interact(f"The Matrix {names['mx'].__version__}. There is: {has}mx. Leave with Ctrl+D", local=names, exitmsg="")


def with_project() -> dict:
    import matrix as mx

    folder = project_folder()
    return {"mx": mx, "project": mx.open(folder) if folder else None}


def check_trust(file: Path) -> None:
    """A script that came with a project of someone else runs only when the user has said so."""
    if not file.is_file():
        raise MatrixError("E-NOTFOUND", f"There is no file {file}", "Check the name")
    folder = project_folder(file.parent)
    if folder and not _core.is_trusted(folder):
        raise MatrixError("E-DECLINED", f"{folder} is not trusted, so its scripts do not run",
                          f"Read the script. If it is safe: matrix trust {folder}")  # fmt: skip


def do_log(run: str) -> dict:
    """All that a run and its solver have said so far. Nothing is waited for."""
    from matrix.project import Project
    from matrix.results import Run

    folder = Path(run)
    if not (folder / "run.json").is_file():
        with Project(_core.Session("command line")) as project:
            project._session.open(project_folder() or Path.cwd())
            folder = project.folder / project._session.find_run(run)["file"]
    return {"log": Run(folder).log()}


def open_window(project: str | None) -> str:
    """Starts the window in place of this program. If that cannot be done, says why."""
    if not (os.environ.get("DISPLAY") or os.environ.get("WAYLAND_DISPLAY")):
        return "There is no screen here, so the window cannot open. These commands do the same work without it:"
    program = Path(_core.__file__).parents[2] / "apps/desktop/matrix-window"
    if not program.is_file():
        return ("The window is not part of this copy. Get it with: pixi run -e window build-window\n"
                "Start it with: pixi run -e window window\nThese commands do the same work without it:")  # fmt: skip
    os.execv(program, [str(program), *([project] if project else [])])
