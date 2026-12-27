"""One step on one file, with no project."""

import os
import time
from dataclasses import dataclass, field
from pathlib import Path

from matrix import _core
from matrix.errors import MatrixError, Problem

FAR = 4  # times the allowed change. From here on a shape should be looked at


@dataclass(frozen=True)
class Report:
    """What is in a file with a shape or a mesh, and what is wrong with it."""

    file: str
    kind: str  # surface or mesh
    points: int
    triangles: int  # of the skin
    elements: int
    pieces: int
    closed: bool
    volume_m3: float
    area_m2: float
    low_m: tuple[float, float, float]
    high_m: tuple[float, float, float]
    worst_shape: float | None  # 1 is a regular element, 0 is flat
    problems: tuple[Problem, ...]


@dataclass(frozen=True)
class Quality:
    """How good a new mesh is, and how far it is from the shape."""

    file: str
    points: int
    elements: int
    inverted: int
    worst_shape: float
    worst_element: int  # from 1
    volume_m3: float
    volume_change: float  # as a part of the shape's volume
    largest_move_m: float  # between both skins, looking from both sides
    size_m: float
    max_change_m: float
    tries: int  # above 1 if the mesh first fell into pieces
    seconds: float
    problems: tuple[Problem, ...]  # with the shape, or with how it was meshed. The mesh is there all the same
    mesh: _core.Mesh = field(repr=False, compare=False)


def check(source: str | Path, unit: str | None = None) -> Report:
    """Checks an STL, OBJ, or Gmsh file: mx.check("scan.stl", unit="mm")."""
    found = _core.check_file(source, unit)
    skin = found.surface
    return Report(
        file=str(source),
        kind="mesh" if found.is_mesh else "surface",
        points=found.points,
        triangles=found.triangles,
        elements=found.elements,
        pieces=skin.pieces,
        closed=skin.closed,
        volume_m3=found.quality.volume_m3 if found.is_mesh else skin.volume_m3,
        area_m2=skin.area_m2,
        low_m=tuple(skin.low),
        high_m=tuple(skin.high),
        worst_shape=found.quality.worst_shape if found.is_mesh else None,
        problems=tuple(Problem(*problem) for problem in found.problems),
    )


def mesh(source: str | Path, target: str | Path, unit: str | None = None, size: str | None = None,
         max_change: str | None = None, cores: int = 1, limit: str = "10 min") -> Quality:  # fmt: skip
    """Fills a shape with elements: mx.mesh("scan.stl", "scan.msh", unit="mm", size="2 mm").

    Without a size, elements are 1/20 of the shape's diagonal, and the skin may move by 1/1000.
    """
    made, seconds = make_mesh(
        source, target, unit, above_zero("size", size, "length"), above_zero("max_change", max_change, "length"),
        usable_cores(cores), above_zero("limit", limit, "time"),
    )  # fmt: skip
    return quality(target, made, seconds)


def above_zero(name: str, text: str | None, kind: str) -> float:
    """In SI units. 0 stands for "not given"."""
    if text is None:
        return 0.0
    value = _core.parse_quantity(text, kind)
    if not value > 0:
        raise MatrixError("E-INPUT", f"{name} is {text}", "Give a value above 0, or leave it out")
    return value


def usable_cores(wanted: int) -> int:
    """Never more than this computer has."""
    if wanted < 1:
        raise MatrixError("E-INPUT", f"Cores is {wanted}", "Give 1 or more")
    return min(wanted, os.process_cpu_count() or 1)


def make_mesh(source, target, unit, size_m, max_change_m, cores, limit_s):
    start = time.monotonic()
    made = _core.mesh_file(source, target, unit, size_m, max_change_m, cores, limit_s)
    return made, time.monotonic() - start


def shape_warnings(problems: list[tuple[str, str, str]]) -> list[Problem]:
    """Faults of a shape that the mesher works around, so nobody would see them."""
    fix = "The mesher closes small holes only. Compare the mesh with the real part, or repair the shape"
    return [Problem(code, f"The shape has a fault: {text}", fix, level="warn") for code, text, _ in problems]


def quality(target, made: _core.MeshedFile, seconds: float) -> Quality:
    problems = shape_warnings(made.before_problems)
    if made.change.largest_move_m > FAR * made.max_change_m:
        problems.append(Problem(
            "E-SHAPE", f"The skin moved by {1e3 * made.change.largest_move_m:.3g} mm at one place, and "
            f"{1e3 * made.max_change_m:.3g} mm is allowed",
            "This happens at thin tips and closed holes. Look there, or use smaller elements", level="warn",
        ))  # fmt: skip
    return Quality(
        file=str(target),
        points=len(made.mesh.points),
        elements=len(made.mesh.tets),
        inverted=len(made.quality.inverted),
        worst_shape=made.quality.worst_shape,
        worst_element=made.quality.worst + 1,
        volume_m3=made.quality.volume_m3,
        volume_change=made.change.volume_change,
        largest_move_m=made.change.largest_move_m,
        size_m=made.size_m,
        max_change_m=made.max_change_m,
        tries=made.tries,
        seconds=seconds,
        problems=tuple(problems),
        mesh=made.mesh,
    )
