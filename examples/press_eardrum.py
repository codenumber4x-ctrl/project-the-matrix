"""Presses on the right eardrum of Z-Anatomy with the pressure of quiet speech, and compares its movement with a
measured one.

pixi run matrix-python examples/press_eardrum.py TARGET_FOLDER [ELEMENT_SIZE_IN_MM | MESH.msh] [SPLITS]

First run packaging/anatomy/fetch_ear.sh. Elements of 0.2 mm are cut in eight once, which takes
about a minute on two cores. They are still far too stiff, see docs/references/ear-shapes.md.
The folder gets the mesh, one .vtu file for ParaView and one folder with FEBio's files for each run, and
summary.json. All of them are non-commercial and private, see docs/decisions/0026.

A study file cannot say "press on this side" or "hold this rim" yet, so this script chooses the points itself.

What is not as in an ear: the pressure stands still, instead of swinging. The hammer, its joint with the drum, the
other small bones, and the cochlea are not there, because one solve takes one part. Instead there are two
runs: "free" without a hammer, and "handle" with the drum held where the handle of the hammer lies on it. A
real hammer moves a little, so a real eardrum should be between them.
"""

import json
import os
import sys
from pathlib import Path

import numpy as np

import matrix as mx
from matrix import _core

EAR = Path(os.environ.get("MATRIX_ANATOMY", Path(__file__).parents[1] / ".anatomy")) / "ear"
PRESSURE_PA = 0.02  # 60 dB, 20 micropascal being 0 dB
RIM_M = 0.12e-3  # the drum is 0.1 mm thick, so this takes the whole rim
HANDLE_M = 0.15e-3  # drum closer to the handle than this counts as grown together with it

# Two eardrums, fitted at 70 Hz: https://doi.org/10.1016/j.heares.2014.03.002, De Greef and others, 2014,
# who also give 0.3 and 1200 kg/m3. The density plays no part while nothing swings.
STIFFNESS_PA = {"softer": 10e6, "stiffer": 40e6}
POISSON, DENSITY = 0.3, 1200.0

# Largest movement of the drum at 500 Hz, a whole ear, one bone of three alike. Below about 1 kHz the ear acts
# mostly as a spring, so a pressure that stands still is a fair stand-in: https://doi.org/10.1016/j.heares.2009.12.024
MEASURED_M_PER_PA = 0.1e-6


def rim_of(skin, side: np.ndarray) -> np.ndarray:
    """Corners where the skin turns from one side to the other."""
    triangles = np.array(skin.triangles)
    edges = np.sort(np.concatenate([triangles[:, [0, 1]], triangles[:, [1, 2]], triangles[:, [2, 0]]]), axis=1)
    order = np.lexsort(edges.T)
    edges, owner = edges[order], np.tile(np.arange(len(triangles)), 3)[order]
    first, second = owner[::2], owner[1::2]  # a closed skin has two triangles at each edge
    return np.array(skin.points)[np.unique(edges[::2][side[first] != side[second]])]


def closest(points: np.ndarray, others: np.ndarray) -> np.ndarray:
    return np.concatenate(
        [
            np.linalg.norm(p[:, None] - others, axis=2).min(axis=1)
            for p in np.array_split(points, 1 + len(points) // 500)
        ]
    )


def split(solid):
    """Cuts each element into eight, with new points in the middle of the edges. The shape stays the same."""
    points, tets = np.array(solid.points), np.array(solid.tets)
    pairs = np.array([[0, 1], [0, 2], [0, 3], [1, 2], [1, 3], [2, 3]])
    edges, number = np.unique(np.sort(tets[:, pairs].reshape(-1, 2), axis=1), axis=0, return_inverse=True)
    a, b, c, d = tets.T
    ab, ac, ad, bc, bd, cd = (number.reshape(-1, 6) + len(points)).T
    parts = [(a, ab, ac, ad), (ab, b, bc, bd), (ac, bc, c, cd), (ad, bd, cd, d),
             (ab, bc, ac, ad), (ab, bd, bc, ad), (bc, cd, ac, ad), (bc, bd, cd, ad)]  # fmt: skip
    new = np.concatenate([np.stack(part, axis=1) for part in parts]).astype(np.int32)
    return _core.Mesh(np.concatenate([points, points[edges].mean(axis=1)]), np.ascontiguousarray(new))


def prepare(solid) -> tuple:
    """The solid moved to zero, where less is lost to rounding, its rim, handle, and pressed skin."""
    place = np.array(solid.points).mean(axis=0)
    hammer = np.array(_core.read_surface(EAR / "malleus-r.stl", "m").points) - place
    solid = _core.Mesh(np.array(solid.points) - place, np.array(solid.tets))
    points, skin = np.array(solid.points), _core.surface_of(solid)
    corners = np.array(skin.points)[np.array(skin.triangles)]
    normals = np.cross(corners[:, 1] - corners[:, 0], corners[:, 2] - corners[:, 0]) / 2  # as long as the area
    inwards = np.linalg.svd(points, full_matrices=False)[2][2]
    inwards *= np.sign(hammer.mean(axis=0) @ inwards)  # the hammer is inside, the ear canal outside
    outside = normals @ inwards < 0
    held = np.flatnonzero(closest(points, rim_of(skin, outside)) < RIM_M)
    handle = np.setdiff1d(np.flatnonzero(closest(points, hammer) < HANDLE_M), held)
    # The skin has its own numbers for the corners. Places are equal to the last digit.
    number = {tuple(p): i for i, p in enumerate(points)}
    triangles = np.array([number[tuple(p)] for p in np.array(skin.points)])[np.array(skin.triangles)]
    push = np.zeros_like(points)  # area times direction, a third for each corner
    for corner in range(3):
        np.add.at(push, triangles[outside, corner], -normals[outside] / 3)
    return solid, held, handle, push, inwards


def solve(solid, held: np.ndarray, push: np.ndarray, stiffness_Pa: float, folder: Path):
    material = _core.febio.Material()
    material.youngs_modulus_Pa, material.poisson_ratio, material.density_kg_m3 = stiffness_Pa, POISSON, DENSITY
    free = np.setdiff1d(np.flatnonzero(np.abs(push).max(axis=1) > 0), held)
    loads = [(np.array([i], dtype=np.int32), tuple(PRESSURE_PA * push[i])) for i in free]
    folder.mkdir()
    return _core.febio.solve(
        solid, material, None, [(held.astype(np.int32), (0.0, 0.0, 0.0))], loads, 1, folder, 900.0, 2
    )


def main(target: Path, size_or_mesh: str, splits: int) -> dict:
    target.mkdir(parents=True)
    if size_or_mesh.endswith(".msh"):
        solid = _core.read_mesh(size_or_mesh)
    else:
        solid = mx.mesh(EAR / "tympanic-membrane-r.stl", target / "mesh.msh", unit="m", size=f"{size_or_mesh} mm",
                        max_change="0.01 mm", limit="15 min").mesh  # fmt: skip
    for _ in range(splits):
        solid = split(solid)
    if _core.check_quality(solid).inverted:
        raise SystemExit("Some elements are inside out")
    solid, rim, handle, push, inwards = prepare(solid)
    print(f"{len(solid.tets)} elements, {len(rim)} points held at the rim, {len(handle)} at the handle")
    summary = {
        "elements": len(solid.tets),
        "pressure_Pa": PRESSURE_PA,
        "pressed_area_mm2": float((push @ inwards).sum() * 1e6),
        "measured_nm_per_Pa": MEASURED_M_PER_PA * 1e9,
        "runs": {},
    }
    for name, held in (("free", rim), ("handle", np.concatenate([rim, handle]))):
        for word, stiffness_Pa in STIFFNESS_PA.items():
            result = solve(solid, held, push, stiffness_Pa, target / f"{name}-{word}")
            move = np.array(result.move_m)
            reaction = np.array(result.reaction_N).sum(axis=0)
            carried = PRESSURE_PA * np.delete(push, held, axis=0).sum(axis=0)
            run = {
                "largest_nm_per_Pa": np.linalg.norm(move, axis=1).max() / PRESSURE_PA * 1e9,
                "swept_volume_mm3_per_kPa": (move * push).sum() / PRESSURE_PA * 1e12,
                "over_measured": np.linalg.norm(move, axis=1).max() / PRESSURE_PA / MEASURED_M_PER_PA,
                "forces_do_not_balance_by": np.linalg.norm(reaction + carried) / np.linalg.norm(carried),
                "largest_stress_Pa": float(np.abs(np.array(result.stress_Pa)).max()),
                "seconds": result.seconds,
            }
            summary["runs"][f"{name}-{word}"] = {key: float(value) for key, value in run.items()}
            _core.write_vtu(target / f"{name}-{word}.vtu", solid, [("movement (m)", True, np.ascontiguousarray(move)),
                            ("stress (Pa)", False, np.ascontiguousarray(result.stress_Pa))])  # fmt: skip
            nm, times = run["largest_nm_per_Pa"], run["over_measured"]
            print(f"{name}, {word}: {nm:.4g} nm for each Pa, {times:.2f} times the measured one")
    (target / "summary.json").write_text(json.dumps(summary, indent=1), encoding="utf-8")
    return summary


if __name__ == "__main__":
    main(Path(sys.argv[1]), sys.argv[2] if len(sys.argv) > 2 else "0.2", int(sys.argv[3]) if len(sys.argv) > 3 else 1)
