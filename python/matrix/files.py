"""One step on one file, with no project."""

import json
import os
import time
from dataclasses import dataclass, field
from pathlib import Path

from matrix import _core
from matrix.errors import MatrixError, Problem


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
    format: str = ""  # such as STL
    bodies: tuple[str, ...] = ()  # names of the parts in a CAD file
    regions: tuple[str, ...] = ()  # names of the groups in a mesh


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


@dataclass(frozen=True)
class RepairReport:
    """Every change that a repair made, and what is still wrong."""

    file: str
    changes: tuple[str, ...]  # empty if nothing was wrong
    largest_move_m: float
    volume_change: float  # as a part of the volume before
    before: dict
    after: dict
    problems: tuple[Problem, ...]  # what is left


@dataclass(frozen=True)
class ExportReport:
    """What was written, and what the format cannot hold."""

    file: str
    format: str
    unit: str
    points: int
    triangles: int
    elements: int
    lost: tuple[Problem, ...]


def check(source: str | Path, unit: str | None = None) -> Report:
    """Checks a shape or a mesh of any known format: mx.check("scan.stl", unit="mm")."""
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
        problems=tuple(Problem(*problem) for problem in found.problems)
        + tuple(Problem(*warning, level="warn") for warning in found.warnings),
        format=found.format,
        bodies=tuple(found.bodies),
        regions=tuple(found.regions),
    )


def mesh(source: str | Path, target: str | Path, unit: str | None = None, size: str | None = None,
         max_change: str | None = None, cores: int = 1, limit: str = "10 min", mesher: str = "",
         options: dict | None = None) -> Quality:  # fmt: skip
    """Fills a shape with elements: mx.mesh("scan.stl", "scan.msh", unit="mm", size="2 mm").

    Without a size, elements are 1/20 of the shape's diagonal, and the skin may move by 1/1000. `options` are
    settings of the mesher itself, such as {"coarsen": True}.
    """
    made, seconds = make_mesh(
        source, target, unit, above_zero("size", size, "length"), above_zero("max_change", max_change, "length"),
        usable_cores(cores), above_zero("limit", limit, "time"), mesher, options,
    )  # fmt: skip
    return quality(target, made, seconds)


def repair(source: str | Path, target: str | Path, unit: str | None = None, join: str | None = None,
           largest_hole: str | None = None, smallest_piece: str | None = None,
           max_change: str | None = None) -> RepairReport:  # fmt: skip
    """Repairs a scan and saves it: mx.repair("scan.stl", "clean.stl", unit="mm", largest_hole="5 mm")."""
    done, left = file_command(
        "RepairFile", source, target, units=unit, join=join, largest_hole=largest_hole,
        smallest_piece=smallest_piece, max_change=max_change,
    )  # fmt: skip
    return RepairReport(
        file=str(target),
        changes=tuple(f"{c['count']} {c['what']}: {c['detail']}" for c in done["changes"]),
        largest_move_m=done["largest_move_m"],
        volume_change=done["volume_change"],
        before=done["before"],
        after=done["after"],
        problems=left,
    )


def convert(source: str | Path, target: str | Path, unit: str | None = None, to_unit: str | None = None,
            version: str | None = None, fineness: str | None = None) -> ExportReport:  # fmt: skip
    """Changes the format: mx.convert("bone.step", "bone.stl"). The ending of the target chooses it."""
    done, lost = file_command(
        "ConvertFile", source, target, units=unit, to_units=to_unit, version=version, fineness=fineness
    )
    return ExportReport(**{key: done[key] for key in ("file", "format", "unit", "points", "triangles", "elements")}, lost=lost)


def file_command(name: str, source, target, **inputs) -> tuple[dict, tuple[Problem, ...]]:
    given = {key: value for key, value in inputs.items() if value is not None}
    answer = json.loads(_core.file_command(name, json.dumps({"source": str(source), "target": str(target)} | given)))
    return answer["value"], tuple(Problem(*warning, level="warn") for warning in answer["warnings"])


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


def make_mesh(source, target, unit, size_m, max_change_m, cores, limit_s, mesher="", options=None):
    own = {key: value if isinstance(value, str) else json.dumps(value) for key, value in (options or {}).items()}
    start = time.monotonic()
    made = _core.mesh_file(source, target, unit, size_m, max_change_m, cores, limit_s, mesher, own)
    return made, time.monotonic() - start


def shape_warnings(problems: list[tuple[str, str, str]]) -> list[Problem]:
    """Faults of a shape that the mesher works around, so nobody would see them."""
    fix = "The mesher closes small holes only. Compare the mesh with the real part, or repair the shape"
    return [Problem(code, f"The shape has a fault: {text}", fix, level="warn") for code, text, _ in problems]


def quality(target, made: _core.MeshedFile, seconds: float) -> Quality:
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
        problems=tuple(Problem(*warning, level="warn") for warning in made.warnings),
        mesh=made.mesh,
    )
