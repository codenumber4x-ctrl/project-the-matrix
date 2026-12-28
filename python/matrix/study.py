"""Checks and runs studies. The work is done in C++, in engine/study."""

from collections.abc import Callable
from dataclasses import dataclass
from pathlib import Path

import numpy as np

from matrix import _core
from matrix.errors import Problem
from matrix.files import usable_cores


@dataclass(frozen=True)
class Run:
    """A finished run. The arrays are in SI units, one row for each point or element of `mesh`."""

    folder: Path
    summary: dict
    mesh: _core.Mesh
    move_m: np.ndarray
    reaction_N: np.ndarray
    stress_Pa: np.ndarray  # Cauchy: xx yy zz xy yz xz
    von_mises_Pa: np.ndarray
    volume_ratio: np.ndarray
    fibres: np.ndarray | None
    rounding_N: float = 0.0  # forces below this are only rounding


def check(study_file: str | Path) -> list[Problem]:
    """Finds problems, starts nothing."""
    return list(_core.check_study(study_file))


def run(study_file: str | Path, target_folder: str | Path | None = None, cores: int | None = None,
        mesh: str | Path | None = None, say: Callable[[str], None] = lambda text: None,
        allow_holes: bool = False) -> Run:  # fmt: skip
    """Runs a study and waits: mx.run("femur-stance.yaml", "runs/first").

    Without a folder, a new one is made in runs/. `cores` and `mesh` (a finished .msh file) win over the
    study. `say` gets a line of text at each step. A shape with holes is refused, unless `allow_holes` or the
    study says otherwise.
    """
    wanted_cores = 0 if cores is None else usable_cores(cores)
    return Run(**_core.run_study(study_file, target_folder, wanted_cores, mesh, allow_holes, say))
