"""Runs a study: checks it, meshes the part, solves, and writes a run folder."""

import contextlib
import dataclasses
import hashlib
import json
import math
import os
import platform
import time
from collections.abc import Callable
from datetime import datetime, timezone
from pathlib import Path

import numpy as np
import yaml

from matrix import _core, files
from matrix.engine.study.file import ACTIVE, Project, Reading, Study, read_study
from matrix.errors import MatrixError, Problem
from matrix.manager import registry

BALANCE_LIMIT = 1e-6  # of the largest force. FEBio itself is told to reach 1e-9

NOT_VALIDATED = Problem(
    "NOTE", "This result was not compared with a measurement",
    "Use it to see how the program works, not to judge a body", level="warn",
)  # fmt: skip


@dataclasses.dataclass(frozen=True)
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


@dataclasses.dataclass(frozen=True)
class Prepared:
    """A checked study with its own new folder, ready to be solved now or later."""

    study_file: Path
    text: bytes  # of the study, as it was when it was checked
    reading: Reading
    project: Project
    folder: Path
    from_command: list[str]
    versions: dict[str, str]


Tell = Callable[[str, float, str], None]  # step, its share from 0 to 1 or below 0 if not known, text


def run_study(study_file: str | Path, folder: str | Path | None = None, cores: int | None = None,
              mesh: str | Path | None = None, say: Callable[[str], None] = lambda text: None,
              allow_holes: bool = False) -> Run:  # fmt: skip
    """`cores`, `mesh`, and `allow_holes` win over the study. `mesh` is a finished .msh file, which makes a run repeatable."""
    prepared = prepare(study_file, folder, cores, mesh, allow_holes)
    return solve(prepared, lambda step, share, text: say(text))


def prepare(study_file: str | Path, folder: str | Path | None = None, cores: int | None = None, mesh: str | Path | None = None,
            allow_holes: bool = False, project: Project = Project()) -> Prepared:  # fmt: skip
    """Checks everything that can be checked before meshing, and makes the folder of the run."""
    study_file = Path(study_file)
    reading = read_study(study_file, project)
    mistakes = [problem for problem in reading.problems if problem.level == "stop"]
    if mistakes:
        raise MatrixError("E-CHECK", f"{study_file} has {len(mistakes)} mistake{'s' if len(mistakes) > 1 else ''}",
                          "Correct the marked fields", tuple(mistakes))  # fmt: skip
    study = reading.study
    from_command = []
    if cores is not None:
        study.cores = files.usable_cores(cores)
        from_command.append("resources.cores")
    if mesh is not None:
        study.mesh_file = Path(mesh).absolute()
        if not study.mesh_file.is_file():
            raise MatrixError("E-NOTFOUND", f"There is no file {mesh}", "Make it with: matrix mesh SHAPE -o MESH.msh")
        study.size_m = study.max_change_m = 0.0
        from_command.append("mesh.file")
    if allow_holes and not study.allow_holes:
        study.allow_holes = True
        from_command.append("mesh.allow_holes")
    refuse_holes(study)
    if study.raw is not None:
        _core.febio.check_raw(json.dumps(study.raw))
    _core.febio.check_room(study.shape, study.units, study.size_m, study.mesh_file or "", Path(folder or "runs").absolute())
    if project.folder:
        study.changed_settings = json.loads(_core.febio.settings_of(project.folder))
    versions = {name: registry.tool_version(name) for name in registry.TOOLS if name != "ftetwild" or not study.mesh_file}
    text = study_file.read_bytes()
    return Prepared(study_file.absolute(), text, reading, project, make_folder(folder, study), from_command, versions)


def refuse_holes(study: Study):
    """Decision 0025. A mesher fills a shape with holes without complaint, and the result can look right and be wrong."""
    holes = _core.find_problems(_core.read_surface(study.shape, study.units)).open_edges
    if holes and not study.allow_holes:
        raise MatrixError("E-SHAPE", f"The shape of {study.part} has holes, with {holes} open edges",
                          "Repair the shape. To run all the same, write allow_holes: true under mesh")  # fmt: skip


def solve(prepared: Prepared, tell: Tell) -> Run:
    try:
        return do_solve(prepared, tell)
    except MatrixError as error:
        text = json.dumps({"code": error.code, "what": error.text, "next": error.fix}, indent=2)
        with contextlib.suppress(MatrixError):  # on a full disk, the first error says more than this one
            _core.write_safely(prepared.folder / "error.json", text + "\n")
        raise


def make_folder(folder: str | Path | None, study: Study) -> Path:
    """A new folder, away from the original shape. Old results are never replaced."""
    if folder is None:
        folder = Path("runs") / f"{study.name}-{datetime.now():%Y%m%d-%H%M%S}"
    folder = Path(folder).absolute()
    if folder.resolve().is_relative_to(study.shape.resolve().parent):
        raise MatrixError("E-INPUT", f"{folder} lies in the folder of the original shape", "Choose another folder")
    try:
        folder.mkdir(parents=True, exist_ok=True)
        if any(folder.iterdir()):
            raise MatrixError("E-INPUT", f"{folder} is not empty", "Choose a new folder. Results are never replaced")
    except OSError as error:
        raise MatrixError("E-DISK", f"{folder} cannot be made: {error.strerror}", "Choose another folder") from None
    return folder


def fingerprint(path: Path) -> str:
    with path.open("rb") as file:
        return hashlib.file_digest(file, "sha256").hexdigest()


def as_plain(value):
    """Only what YAML and JSON can hold."""
    if dataclasses.is_dataclass(value) and not isinstance(value, type):
        return {f.name: as_plain(getattr(value, f.name)) for f in dataclasses.fields(value)}
    if isinstance(value, dict):
        return {str(key): as_plain(one) for key, one in value.items()}
    if isinstance(value, list | tuple | np.ndarray):
        return [as_plain(one) for one in value]
    if isinstance(value, np.generic):
        value = value.item()
    if isinstance(value, float) and not math.isfinite(value):
        return None  # JSON has no word for it
    return str(value) if isinstance(value, Path) else value


def without_home(path: Path, study_folder: Path, project: Project) -> str:
    """A path that says nothing about this computer or its user, because results are passed on."""
    for start, folder in (("$MATRIX_ANATOMY/", registry.anatomy_folder()), ("", project.folder), ("", study_folder)):
        if folder and path.is_relative_to(folder):
            return start + str(path.relative_to(folder))
    return path.name


def get_mesh(study: Study, folder: Path, tell: Tell) -> tuple[_core.Mesh, dict, dict, list[Problem]]:
    """The mesh, what is known about it, the seconds it took, and warnings. A copy is kept in the run folder."""
    if study.mesh_file is None:
        tell("mesh", -1.0, f"Meshing {study.part} with fTetWild")
        made, seconds = files.make_mesh(study.shape, folder / "mesh.msh", study.units, study.size_m,
                                        study.max_change_m, study.cores, study.time_s)  # fmt: skip
        study.size_m, study.max_change_m = made.size_m, made.max_change_m
        facts = dict(vars(files.quality("mesh.msh", made, seconds)))
        problems = facts.pop("problems")
        return made.mesh, {name: facts[name] for name in facts if name not in ("mesh", "seconds")}, {"mesh": seconds}, problems

    tell("mesh", -1.0, f"Reading the mesh {study.mesh_file}")
    solid = _core.read_mesh(study.mesh_file)
    quality = _core.check_quality(solid)
    shape = _core.read_surface(study.shape, study.units)
    change = _core.measure_change(shape, _core.surface_of(solid))
    if change.largest_move_m > 0.1 * np.ptp(shape.points, axis=0).max():
        raise MatrixError("E-INPUT", f"{study.mesh_file} is not a mesh of {study.shape.name}", "Give the mesh of this shape")
    _core.write_msh(folder / "mesh.msh", solid)
    return solid, {
        "file": "mesh.msh", "points": len(solid.points), "elements": len(solid.tets),
        "inverted": len(quality.inverted), "worst_shape": quality.worst_shape, "worst_element": quality.worst + 1,
        "volume_m3": quality.volume_m3, "volume_change": change.volume_change, "largest_move_m": change.largest_move_m,
    }, {}, files.shape_warnings(_core.problems_of(_core.find_problems(shape)))  # fmt: skip


def do_solve(prepared: Prepared, tell: Tell) -> Run:
    reading, folder, study = prepared.reading, prepared.folder, prepared.reading.study
    begin = time.monotonic()

    def shown(path: Path) -> str:
        return without_home(path, prepared.study_file.parent, prepared.project)

    inputs = {shown(prepared.study_file): hashlib.sha256(prepared.text).hexdigest()}
    inputs |= {shown(path): fingerprint(path) for path in (study.shape, study.mesh_file) if path}
    _core.write_safely(folder / "study.yaml", prepared.text.decode("utf-8"))

    solid, mesh_facts, seconds, mesh_problems = get_mesh(study, folder, tell)
    # Every value that is used, in SI, and which of them the study does not name
    settings = as_plain(study) | {"from_defaults": reading.defaults, "from_command": prepared.from_command}
    for name in ("shape", "mesh_file"):
        if path := getattr(study, name):
            settings[name] = shown(path)
    _core.write_safely(folder / "settings.yaml", yaml.safe_dump(settings, sort_keys=False, allow_unicode=True))

    # Regions lie along the longest direction of the original shape, so the mesh does not change it.
    axis = _core.long_axis(_core.read_surface(study.shape, study.units).points)
    regions = {name: _core.select_along(solid.points, axis, *shares) for name, shares in study.regions.items()}
    for name, points in regions.items():
        if len(points) == 0:
            raise MatrixError("E-INPUT", f'The region "{name}" holds no points of the mesh',
                              "Make the region longer, or the elements smaller")  # fmt: skip
    fibres = None
    if ACTIVE in study.models:
        tell("fibres", -1.0, "Finding the fibre directions")
        fibres = _core.make_fibres(solid, *(regions[name] for name in study.fibres))

    tell("solve", 0.0, f"Solving {len(solid.tets)} elements with FEBio")
    left_s = study.time_s - (time.monotonic() - begin)  # one limit for the mesher and the solver together
    if left_s <= 0:
        raise MatrixError("E-TOOL", f"The time of the study, {study.time_s:g} s, was used up before solving",
                          "Allow more time in resources.time, or use larger elements")  # fmt: skip
    results = SOLVERS[study.solver](study, solid, regions, fibres, folder, left_s)
    seconds["solver"] = results.seconds

    stress = results.stress_Pa
    run = Run(folder, {}, solid, results.move_m, results.reaction_N, stress, von_mises(stress), results.volume_ratio, fibres,
              results.rounding_N)
    fields = [
        ("movement (m)", True, run.move_m),
        ("reaction (N)", True, run.reaction_N),
        ("stress (Pa)", False, run.stress_Pa),
        ("von Mises stress (Pa)", False, run.von_mises_Pa),
        ("volume ratio", False, run.volume_ratio),
    ]
    if fibres is not None:
        fields.append(("fibres", False, fibres))
    _core.write_vtu(folder / "result.vtu", solid, fields)
    outputs = {name: fingerprint(folder / name) for name in ("mesh.msh", "model.feb", "result.vtu")}

    found = numbers(run, study, regions)
    balanced = balance(run, study, regions)
    notes = [str(p) for p in (*reading.problems, *mesh_problems) if p.level == "warn"] + [str(NOT_VALIDATED)]
    notes += outside_range(run, study)
    if balanced["passed"] is None:
        notes.append("The study holds or loads the part in the words of the solver, so the balance of forces was not judged")
    elif balanced["force_left_over"] is None:
        notes.append("No force acts on the part. What is left is rounding")
    if (share := found["share_of_volume_changed_by_over_10_percent"]) > 0:
        notes.append(f"{100 * share:.2g} % of the volume grew or shrank by more than a tenth, which bone and muscle do not do. "
                     "Do not trust the stress there")  # fmt: skip
    seconds["total"] = time.monotonic() - begin
    run.summary.update(as_plain({
        "format": 1,
        "study": study.name,
        "finished": datetime.now(timezone.utc).isoformat(timespec="seconds"),
        "credit": study.credit,
        "versions": {"matrix": _core.__version__, "python": platform.python_version(), "numpy": np.__version__} | prepared.versions,
        "computer": {"system": platform.platform(), "cores": os.cpu_count(), "cores_used": study.cores},
        "seconds": seconds,
        "inputs_sha256": inputs,
        "outputs_sha256": outputs,
        "mesh": mesh_facts,
        "long_axis": axis,
        "regions": {name: {"points": len(points)} for name, points in regions.items()},
        "results": found,
        "balance": balanced,
        "warnings": notes,
    }))  # fmt: skip
    _core.write_safely(folder / "summary.json", json.dumps(run.summary, indent=2, ensure_ascii=False) + "\n")
    if run.summary["balance"]["passed"] is False:
        raise MatrixError("E-RESULT", "The forces do not balance", f"Do not use the result. See {folder / 'summary.json'}")
    tell("save", 1.0, "Done")
    return run


def solve_with_febio(study: Study, solid, regions, fibres, folder: Path, limit_s: float):
    material = _core.febio.Material()
    material.youngs_modulus_Pa = study.values["youngs_modulus"].si
    material.poisson_ratio = study.values["poisson_ratio"].si
    material.density_kg_m3 = study.values["density"].si
    if ACTIVE in study.models:
        material.active_stress_Pa = study.values["active_stress"].si
        material.force_length_width = study.values["force_length_width"].si
        material.activation = study.activation
    moves = [(regions[c.where], c.value) for c in study.conditions if c.kind in ("hold", "move")]
    loads = [(regions[c.where], c.value) for c in study.conditions if c.kind == "load"]
    return _core.febio.solve(solid, material, fibres, moves, loads, study.steps, folder, limit_s, study.cores,
                              json.dumps(study.raw), json.dumps(study.changed_settings))  # fmt: skip


# Another solver is added here, with its adapter.
SOLVERS = {"febio": solve_with_febio}


def von_mises(stress: np.ndarray) -> np.ndarray:
    xx, yy, zz, xy, yz, xz = stress.T
    return np.sqrt(((xx - yy) ** 2 + (yy - zz) ** 2 + (zz - xx) ** 2) / 2 + 3 * (xy**2 + yz**2 + xz**2))


def numbers(run: Run, study: Study, regions: dict) -> dict:
    size = np.linalg.norm(run.move_m, axis=1)
    volumes = _core.volumes_of(run.mesh)
    held = {c.where for c in study.conditions if c.kind != "load"}
    loaded = {c.where for c in study.conditions if c.kind == "load"}
    return {
        "largest_movement_m": size.max(),
        "largest_movement_at_m": run.mesh.points[size.argmax()],
        "movement_of_loaded_regions_m": {name: run.move_m[regions[name]].mean(axis=0) for name in sorted(loaded)},
        "force_on_held_regions_N": {name: run.reaction_N[regions[name]].sum(axis=0) for name in sorted(held)},
        "largest_von_mises_Pa": run.von_mises_Pa.max(),
        "von_mises_of_99_percent_of_elements_below_Pa": np.percentile(run.von_mises_Pa, 99),
        "volume_ratio_smallest": run.volume_ratio.min(),
        "volume_ratio_largest": run.volume_ratio.max(),
        "share_of_volume_changed_by_over_10_percent": volumes[np.abs(run.volume_ratio - 1) > 0.1].sum() / volumes.sum(),
    }


def outside_range(run: Run, study: Study) -> list[str]:
    """Where the material was used beyond what its values stand for: the worst place on each side."""
    if study.valid_strain is None:
        return []
    low, high = study.valid_strain
    smallest, largest = _core.principal_strains(run.mesh, run.move_m).T
    notes = []
    for worst, strains, bad in ((smallest.argmin(), smallest, smallest < low), (largest.argmax(), largest, largest > high)):
        if bad.any():
            x, y, z = 1e3 * run.mesh.points[run.mesh.tets[worst]].mean(axis=0)
            notes.append(f'The material "{study.material}" has a strain of {strains[worst]:.3g} in element {worst + 1}, '
                         f"at {x:.1f}, {y:.1f}, {z:.1f} mm, and its range is {low:g} to {high:g}. "
                         f"{bad.sum()} of {len(bad)} elements are outside. Do not trust the stress there")  # fmt: skip
    return notes


def balance(run: Run, study: Study, regions: dict) -> dict:
    """Loads and reactions together must give no force and no moment, in the moved shape."""
    outer = run.reaction_N.copy()
    for one in study.conditions:
        if one.kind == "load":
            np.add.at(outer, regions[one.where], np.array(one.value) / len(regions[one.where]))
    places = run.mesh.points + run.move_m
    places -= places.mean(axis=0)
    through = [np.linalg.norm(outer[regions[c.where]].sum(axis=0)) for c in study.conditions]
    scale = max(*through, 1e-6 * np.linalg.norm(outer, axis=1).sum())  # the second for parts that only push themselves
    length = np.ptp(run.mesh.points, axis=0).max()
    force = np.linalg.norm(outer.sum(axis=0))
    moment = np.linalg.norm(np.cross(places, outer).sum(axis=0))
    allowed = BALANCE_LIMIT * scale + run.rounding_N
    # Forces that the solver was given in its own words are not among those added up here.
    known = not (study.raw or {}).keys() - {"Control", "Material", "Output"}
    acts = scale > run.rounding_N  # else a share of it would compare rounding with rounding
    return {
        "force_through_the_part_N": scale,
        "force_left_over": force / scale if acts else None,
        "moment_left_over": moment / (scale * length) if acts else None,
        "limit": BALANCE_LIMIT,
        "rounding_N": run.rounding_N,
        "passed": bool(force <= allowed and moment <= allowed * length) if known else None,
    }
