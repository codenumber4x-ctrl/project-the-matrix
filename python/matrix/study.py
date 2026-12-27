"""Checks and runs studies."""

from collections.abc import Callable
from pathlib import Path

from matrix.engine.study.study import Run, check_study, run_study
from matrix.errors import Problem


def check(study_file: str | Path) -> list[Problem]:
    """Finds problems, starts nothing."""
    return check_study(study_file)


def run(study_file: str | Path, target_folder: str | Path | None = None, cores: int | None = None,
        mesh: str | Path | None = None, say: Callable[[str], None] = lambda text: None) -> Run:  # fmt: skip
    """Runs a study and waits: mx.run("femur-stance.yaml", "runs/first").

    Without a folder, a new one is made in runs/. `cores` and `mesh` (a finished .msh file) win over the
    study. `say` gets a line of text at each step.
    """
    return run_study(study_file, target_folder, cores, mesh, say)
