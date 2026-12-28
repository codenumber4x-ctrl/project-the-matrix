"""Checks and runs studies."""

from collections.abc import Callable
from pathlib import Path

from matrix.engine.study.file import check_study
from matrix.engine.study.study import Run, run_study
from matrix.errors import Problem


def check(study_file: str | Path) -> list[Problem]:
    """Finds problems, starts nothing."""
    return check_study(study_file)


def run(study_file: str | Path, target_folder: str | Path | None = None, cores: int | None = None,
        mesh: str | Path | None = None, say: Callable[[str], None] = lambda text: None,
        allow_holes: bool = False) -> Run:  # fmt: skip
    """Runs a study and waits: mx.run("femur-stance.yaml", "runs/first").

    Without a folder, a new one is made in runs/. `cores` and `mesh` (a finished .msh file) win over the
    study. `say` gets a line of text at each step. A shape with holes is refused, unless `allow_holes` or the
    study says otherwise.
    """
    return run_study(study_file, target_folder, cores, mesh, say, allow_holes)
