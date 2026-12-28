"""A study file as Python sees it. It is read and checked in C++, in core/validation."""

from dataclasses import dataclass, field
from pathlib import Path

from matrix import _core
from matrix.errors import Problem

ACTIVE = "active fiber stress"


@dataclass
class Value:
    """A number of a material, and where it comes from."""

    si: float
    text: str
    source: str
    uncertainty: str = ""


@dataclass
class Condition:
    kind: str
    where: str
    value: tuple[float, float, float]  # m for a move, N for a load


@dataclass
class Study:
    """What core/validation/study.hpp reads from a study file, in SI units."""

    name: str
    description: str
    part: str
    shape: Path
    units: str
    credit: str
    mesher: str
    size_m: float  # 0: chosen from the shape
    max_change_m: float
    mesh_file: Path | None  # a finished mesh, in place of a size
    allow_holes: bool
    regions: dict[str, tuple[float, float]]  # shares of the length
    material: str
    models: list[str]
    values: dict[str, Value]
    valid_strain: tuple[float, float] | None  # what the values of the material stand for
    fibres: tuple[str, str] | None  # from this region to that
    step: str
    solver: str
    conditions: list[Condition]
    activation: float
    steps: int
    raw: dict | None  # parts in the words of the solver
    cores: int
    time_s: float
    changed_settings: dict = field(default_factory=dict)  # of the solver, by the project


@dataclass(frozen=True)
class Reading:
    study: Study
    problems: list[Problem]
    defaults: list[str]  # fields that the file leaves out


@dataclass(frozen=True)
class Project:
    """The project a study belongs to. Items are the text that core/validation makes of them."""

    folder: Path | None = None
    items: str = "[]"


def read_study(study_file: str | Path, project: Project = Project()) -> Reading:
    found = _core.read_study(study_file, project.folder, project.items)
    study = Study(**found["study"])
    study.shape = Path(study.shape)
    study.mesh_file = Path(study.mesh_file) if study.mesh_file else None
    study.values = {name: Value(**one) for name, one in study.values.items()}
    study.conditions = [Condition(**one) for one in study.conditions]
    return Reading(study, [Problem(**one) for one in found["problems"]], found["defaults"])


def check_study(study_file: str | Path, project: Project = Project()) -> list[Problem]:
    """All mistakes and warnings, also of the shape. Solves nothing. A missing tool is a problem too."""
    return [Problem(**one) for one in _core.check_study(study_file, project.folder, project.items)]
