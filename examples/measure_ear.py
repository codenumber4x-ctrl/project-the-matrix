"""Measures the ear shapes of Z-Anatomy, and compares them with published human sizes.

pixi run matrix-python examples/measure_ear.py [right|left]

First run packaging/anatomy/fetch_ear.sh. Takes about a minute on two cores. The published numbers are
in LIMITS below, each with its source. OUTSIDE means outside the spread that the source gives. What it found is in
docs/references/ear-shapes.md.
"""

import json
import os
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

import numpy as np

import matrix as mx
from matrix import _core

EAR = Path(os.environ.get("MATRIX_ANATOMY", Path(__file__).parents[1] / ".anatomy")) / "ear"
PEUS = "https://doi.org/10.1007/s00359-020-01430-w"  # small bones: up to 8 ears, and Sim 2007 quoted there
AGRAWAL = "https://doi.org/10.1111/joa.70175"  # cochlea: 100 ears
JEUGHT = "https://doi.org/10.1007/s10162-013-0394-z"  # thickness of the eardrum: 5 healthy ears
DECRAEMER = "https://earlet.biomed.mcgill.ca/~funnell/AudiLab/decraemer_funnell_2008.pdf"  # eardrum: 1 ear

BOZKIR = "https://doi.org/10.1007/s00266-005-6095-1"  # outer ear: 191 men and 150 women, 18 to 25 years
JANZEN = "https://doi.org/10.1371/journal.pone.0232655"  # auditory tube: 254 ears

# Name: (unit, lowest, highest, source). Lowest and highest are the mean minus and plus two standard
# deviations, except where a word says otherwise.
LIMITS = {
    "outer ear, height": ("mm", 53.3, 70.3, BOZKIR + " women minus, to men plus"),
    "auditory tube, length": ("mm", 34.5, 47.2, JANZEN + " lowest and highest of 254 ears"),
    "eardrum, area of one side": ("mm2", 65.4, 65.4, DECRAEMER + " one ear"),
    "eardrum, area seen from the ear canal": ("mm2", 59.7, 59.7, DECRAEMER + " one ear"),
    "eardrum, depth of the cone": ("mm", 1.74, 1.74, DECRAEMER + " one ear"),
    "eardrum, mean thickness": ("mm", 0.078, 0.099, JEUGHT + " lowest and highest of 5 ears"),
    "malleus, length": ("mm", 7.41, 8.89, PEUS),
    "malleus, length of the handle": ("mm", 4.18, 5.38, PEUS),
    "malleus, volume": ("mm3", 8.7, 16.7, PEUS),
    "malleus, mass at 2390 kg/m3": ("mg", 21.1, 39.5, PEUS),
    "incus, centre of mass to stapes": ("mm", 3.99, 4.67, PEUS),
    "incus, centre of mass to short tip": ("mm", 2.86, 3.90, PEUS),
    "incus, volume": ("mm3", 9.8, 19.8, PEUS),
    "incus, mass at 2150 kg/m3": ("mg", 20.2, 43.8, PEUS),
    "stapes, height": ("mm", 2.86, 3.70, PEUS),
    "stapes, footplate length": ("mm", 2.49, 3.13, PEUS),
    "stapes, footplate width": ("mm", 1.05, 1.49, PEUS),
    "stapes, footplate area": ("mm2", 2.37, 3.69, PEUS),
    "stapes, volume": ("mm3", 0.95, 1.91, PEUS),
    "stapes, mass at 2240 kg/m3": ("mg", 3.2, 3.2, PEUS + " mean only"),
    "lever arms, malleus over incus": ("", 1.25, 1.25, PEUS + " mean only"),
    "cochlea, turns with a wall of their own": ("", 2.33, 3.14, AGRAWAL + " lowest and highest of 100 ears"),
    "cochlea, height": ("mm", 3.52, 4.62, AGRAWAL + " lowest and highest of 100 ears"),
    "cochlea, width of the lowest turn": ("mm", 8.5, 10.5, AGRAWAL + " lowest and highest of 100 ears"),
}
NEIGHBOURS = [
    ("tympanic-membrane", "malleus"), ("malleus", "incus"), ("incus", "stapes"), ("stapes", "vestibule"),
    ("stapes", "cochlea"), ("vestibule", "cochlea"), ("cochlea", "cochlear-nerve"),
    ("tympanic-membrane", "temporal-bone"),
    ("malleus", "temporal-bone"), ("incus", "temporal-bone"), ("stapes", "temporal-bone"), ("cochlea", "temporal-bone"),
    ("vestibule", "temporal-bone"), ("auditory-tube", "temporal-bone"), ("cochlear-nerve", "anterior-cochlear-nucleus"),
]  # fmt: skip


class Part:
    """Corners and triangles in mm, as the platform reads them."""

    def __init__(self, name: str, side: str):
        self.file = EAR / f"{name}-{side[0]}.stl"
        skin = _core.read_surface(self.file, "m")
        self.points, self.triangles = np.array(skin.points) * 1e3, np.array(skin.triangles)
        self.corners = self.points[self.triangles]
        a, b, c = self.corners.transpose(1, 0, 2)
        cross = np.cross(b - a, c - a)
        self.areas = np.linalg.norm(cross, axis=1) / 2
        self.normals = cross / np.maximum(2 * self.areas, 1e-30)[:, None]
        self.middles = self.corners.mean(axis=1)

    def centre_of_mass(self) -> np.ndarray:
        """Of a closed part that is the same everywhere."""
        near = self.corners - self.points[0]
        volumes = np.einsum("ij,ij->i", near[:, 0], np.cross(near[:, 1], near[:, 2])) / 6
        return self.points[0] + (volumes[:, None] * near.sum(axis=1) / 4).sum(axis=0) / volumes.sum()


def unit(vector: np.ndarray) -> np.ndarray:
    return vector / np.linalg.norm(vector)


def farthest(points: np.ndarray, place: np.ndarray) -> np.ndarray:
    return points[np.linalg.norm(points - place, axis=1).argmax()]


def from_line(place: np.ndarray, a: np.ndarray, b: np.ndarray) -> float:
    return float(np.linalg.norm(np.cross(place - a, unit(b - a))))


def width(points: np.ndarray, direction: np.ndarray) -> float:
    return float(np.ptp(points @ direction))


def length_of(points: np.ndarray) -> float:
    """The two ends lie farthest apart. Going to and fro a few times finds them."""
    here = points[0]
    for _ in range(6):
        there, here = here, farthest(points, here)
    return float(np.linalg.norm(here - there))


def eardrum(drum: Part) -> tuple[dict, np.ndarray]:
    normal = np.linalg.svd(drum.points - drum.points.mean(axis=0), full_matrices=False)[2][2]
    for _ in range(5):  # the plane through the rim, which is the outline seen along the normal
        flat = drum.points - drum.points.mean(axis=0)
        across = unit(np.cross(normal, [0.0, 0.0, 1.0]))
        x, y = flat @ across, flat @ np.cross(normal, across)
        turn, radius = np.arctan2(y, x), np.hypot(x, y)
        wedge = ((turn + np.pi) / (2 * np.pi) * 36).astype(int) % 36
        rim = np.array([np.flatnonzero(wedge == w)[radius[wedge == w].argmax()] for w in range(36)])
        middle = drum.points[rim].mean(axis=0)
        normal = np.linalg.svd(drum.points[rim] - middle)[2][2]
    facing = drum.normals @ normal
    one_side = min(drum.areas[facing > 0].sum(), drum.areas[facing < 0].sum())
    heights = (drum.points - middle) @ normal
    tip = drum.points[abs(heights).argmax()]
    volume = mx.check(drum.file, unit="m").volume_m3 * 1e9
    return {
        "eardrum, area of one side": one_side,
        "eardrum, area seen from the ear canal": (drum.areas * abs(facing)).sum() / 2,
        "eardrum, depth of the cone": abs(heights).max(),
        "eardrum, mean thickness": volume / one_side,
    }, tip


def small_bones(side: str, marks: dict, umbo: np.ndarray) -> dict:
    malleus, incus, stapes = (Part(name, side) for name in ("malleus", "incus", "stapes"))
    found = {}
    for name, part, density in (("malleus", malleus, 2390), ("incus", incus, 2150), ("stapes", stapes, 2240)):
        volume = mx.check(part.file, unit="m").volume_m3
        found[f"{name}, volume"] = volume * 1e9
        found[f"{name}, mass at {density} kg/m3"] = volume * density * 1e6

    tip = malleus.points[np.linalg.norm(malleus.points - umbo, axis=1).argmin()]  # end of the handle
    tip = farthest(malleus.points, farthest(malleus.points, tip))
    found["malleus, length"] = np.linalg.norm(farthest(malleus.points, tip) - tip)
    found["malleus, length of the handle"] = np.linalg.norm(marks["Lateral process of malleus"] - tip)

    # The footplate: the skin at the far end that faces away from the head.
    away = unit(marks["Base of stapes"] - marks["Articular facet of head of stapes"])
    for _ in range(10):
        place = stapes.middles @ away
        plate = (place > place.max() - 1.0) & (stapes.normals @ away > 0.7)
        away = unit((stapes.areas[plate, None] * stapes.normals[plate]).sum(axis=0))
    outline = stapes.corners[plate].reshape(-1, 3)
    outline = outline - np.outer(outline @ away, away)
    long, short = np.linalg.svd(outline - outline.mean(axis=0), full_matrices=False)[2][:2]
    found["stapes, footplate length"], found["stapes, footplate width"] = width(outline, long), width(outline, short)
    found["stapes, footplate area"] = (stapes.areas * (stapes.normals @ away))[plate].sum()
    found["stapes, height"] = width(stapes.points, away)

    # Both bones turn about a line from the front process of the malleus to the short tip of the incus.
    centre = incus.centre_of_mass()
    joint = incus.points[np.linalg.norm(incus.points - marks["Articular facet of head of stapes"], axis=1).argmin()]
    arms = np.linalg.norm(incus.points - centre, axis=1)
    arms[(incus.points - centre) @ (joint - centre) > 0] = 0  # only the half away from the long tip
    short_tip = incus.points[arms.argmax()]
    front = marks["Anterior process of malleus"]
    found["incus, centre of mass to stapes"] = np.linalg.norm(joint - centre)
    found["incus, centre of mass to short tip"] = np.linalg.norm(short_tip - centre)
    found["lever arm of the malleus"] = from_line(tip, front, short_tip)
    found["lever arm of the incus"] = from_line(joint, front, short_tip)
    found["lever arms, malleus over incus"] = found["lever arm of the malleus"] / found["lever arm of the incus"]
    return found


def hits(start: np.ndarray, direction: np.ndarray, part: Part) -> float:
    """How far one can look from a place until the skin."""
    a, b, c = part.corners.transpose(1, 0, 2)
    side = np.cross(direction, c - a)
    size = ((b - a) * side).sum(axis=1)
    size = np.where(abs(size) < 1e-12, 1e-12, size)
    u = ((start - a) * side).sum(axis=1) / size
    turned = np.cross(start - a, b - a)
    v, far = turned @ direction / size, ((c - a) * turned).sum(axis=1) / size
    return float(far[(u >= 0) & (v >= 0) & (u + v <= 1) & (far > 0)].min(initial=np.inf))


def middle_line(part: Part, base: np.ndarray) -> np.ndarray:
    """Walks up the tube from its open base in steps of 0.25 mm, until the tube has no wall of its own."""
    edges = np.concatenate([part.triangles[:, [0, 1]], part.triangles[:, [1, 2]], part.triangles[:, [2, 0]]])
    pairs, count = np.unique(np.sort(edges, axis=1), axis=0, return_counts=True)
    rim = part.points[np.unique(pairs[count == 1])]
    rim = rim[np.linalg.norm(rim - base, axis=1) < 4]  # not the small hole near the top
    place = rim.mean(axis=0)
    ahead = np.linalg.svd(rim - place)[2][2]
    if hits(place, ahead, part) == np.inf:
        ahead = -ahead
    line, radii, angles = [], [], np.linspace(0, 2 * np.pi, 24, endpoint=False)
    while len(line) < 200:
        place = place + 0.25 * ahead
        across = unit(np.cross(ahead, [0.3, 0.5, 0.8]))
        around = np.outer(np.cos(angles), across) + np.outer(np.sin(angles), np.cross(ahead, across))
        far = np.array([min(hits(place, way, part), 2.0) for way in around])
        if len(radii) > 10 and far.mean() > 1.15 * np.median(radii):
            break
        place = place + (around * far[:, None]).mean(axis=0)
        line.append(place)
        radii.append(far.mean())
        if len(line) > 3:
            ahead = unit(line[-1] - line[-4])
    return np.array(line)


def cochlea(side: str, marks: dict) -> dict:
    part = Part("cochlea", side)
    line = middle_line(part, marks["Base of cochlea"])
    axis = np.linalg.svd(line - line.mean(axis=0))[2][2]
    across = unit(np.cross(axis, [0.0, 0.0, 1.0]))
    plane = np.array([across, np.cross(axis, across)]).T
    seen = line @ plane
    # The circle that fits the tube best gives the middle of the spiral.
    middle = np.linalg.lstsq(np.c_[2 * seen, np.ones(len(seen))], (seen**2).sum(axis=1), rcond=None)[0][:2]
    turns = np.unwrap(np.arctan2(*(seen - middle).T))
    flat = part.points @ plane
    return {
        "cochlea, turns with a wall of their own": abs(turns[-1] - turns[0]) / (2 * np.pi),
        "cochlea, length of this part, middle line": np.linalg.norm(np.diff(line, axis=0), axis=1).sum(),
        "cochlea, height": width(part.points, axis),
        "cochlea, width of the lowest turn": np.linalg.norm(flat[:, None] - flat[None, ::7], axis=2).max(),
    }


CHUNK = 200_000  # pairs of a point and a triangle at a time


def pair_distances(points: np.ndarray, corners: np.ndarray, normals: np.ndarray) -> np.ndarray:
    a, b, c = corners.transpose(1, 0, 2)
    flat = points - ((points - a) * normals).sum(axis=1)[:, None] * normals
    inside, best = np.ones(len(a), dtype=bool), np.full(len(a), np.inf)
    for u, v in ((a, b), (b, c), (c, a)):
        edge = v - u
        inside &= (np.cross(edge, flat - u) * normals).sum(axis=1) >= 0
        share = np.clip(((points - u) * edge).sum(axis=1) / np.maximum((edge * edge).sum(axis=1), 1e-30), 0, 1)
        best = np.minimum(best, np.linalg.norm(u + share[:, None] * edge - points, axis=1))
    return np.where(inside, np.linalg.norm(flat - points, axis=1), best)


def corners_to_skin(one: Part, other: Part) -> float:
    """Smallest distance from the corners of one part to the skin of the other."""
    reach = np.linalg.norm(other.corners - other.middles[:, None], axis=2).max(axis=1)
    best = np.inf
    rows = max(1, CHUNK // len(other.triangles))
    for start in range(0, len(one.points), rows):
        points = one.points[start : start + rows]
        rough = np.linalg.norm(points[:, None] - other.middles[None], axis=2)
        i, j = np.nonzero(rough - reach < min(best, rough.min()))  # only these can be the nearest
        if len(i):
            best = min(best, pair_distances(points[i], other.corners[j], other.normals[j]).min())
    return float(best)


def is_inside(points: np.ndarray, other: Part) -> np.ndarray:
    """From how much of the view the skin fills, which also works for a skin with a small hole."""
    found = [np.zeros(0, dtype=bool)]
    rows = max(1, CHUNK // len(other.triangles))
    for start in range(0, len(points), rows):
        a, b, c = (other.corners[None] - points[start : start + rows, None, None]).transpose(2, 0, 1, 3)
        x, y, z = (np.linalg.norm(q, axis=2) for q in (a, b, c))
        under = x * y * z + (a * b).sum(2) * z + (b * c).sum(2) * x + (c * a).sum(2) * y
        found.append(abs(np.arctan2((a * np.cross(b, c)).sum(2), under).sum(axis=1)) > np.pi)
    return np.concatenate(found)


def between(one_name: str, other_name: str, side: str) -> tuple[float, float]:
    """Smallest gap in mm, and shared volume in mm3, from about 3000 places."""
    one, other = Part(one_name, side), Part(other_name, side)
    low = np.maximum(one.points.min(0), other.points.min(0))
    high = np.minimum(one.points.max(0), other.points.max(0))
    shared = 0.0
    if (high > low).all():
        cell = float(np.cbrt(np.prod(high - low) / 3000))
        lines = [np.arange(a + cell / 2, b, cell) for a, b in zip(low, high, strict=True)]
        places = np.stack(np.meshgrid(*lines, indexing="ij"), -1).reshape(-1, 3)
        for part in sorted((one, other), key=lambda part: len(part.triangles)):
            places = places[is_inside(places, part)]
        shared = len(places) * cell**3
    return min(corners_to_skin(one, other), corners_to_skin(other, one)), shared


def main(side: str) -> None:
    parts = json.loads((EAR / "parts.json").read_text(encoding="utf-8"))["parts"]
    print(f"{'Part':36}{'Size, mm':>22}{'Volume, mm3':>13}{'Area, mm2':>11}{'Open edges':>12}")
    for part in parts:
        if part["side"] == side:
            skin = _core.check_file(EAR / part["file"], "m").surface
            size = " x ".join(f"{1e3 * (h - low):.1f}" for low, h in zip(skin.low, skin.high, strict=True))
            volume = f"{skin.volume_m3 * 1e9:.4g}" if skin.closed else "open"
            print(f"{part['id']:36}{size:>22}{volume:>13}{skin.area_m2 * 1e6:>11.4g}{skin.open_edges:>12}")

    # The atlas names places on the right side only. The left side is its mirror image.
    mirror = np.array([1 if side == "right" else -1, 1, 1])
    marks = {name: np.array(place) * 1e3 * mirror for part in parts for name, place in part["marks"].items()}
    drum, umbo = eardrum(Part("tympanic-membrane", side))
    patches = [p["id"].rsplit("-", 1)[0] for p in parts if p["side"] == side and p["group"] == "outer ear"]
    patches = [
        name for name in patches if name not in ("auricular-region", "posterior-auricular-groove")
    ]  # around the ear
    found = {"outer ear, height": length_of(np.concatenate([Part(name, side).points for name in patches])),
             "auditory tube, length": length_of(Part("auditory-tube", side).points)} | drum  # fmt: skip
    found |= small_bones(side, marks, umbo) | cochlea(side, marks)
    found["eardrum over footplate, area"] = (
        found["eardrum, area seen from the ear canal"] / found["stapes, footplate area"]
    )
    print(f"\n{'Measured':42}{'Atlas':>8}  {'Published':18}")
    for name, value in found.items():
        unit_name, low, high, source = LIMITS.get(name, ("mm" if "arm " in name or "length" in name else "", 0, 0, ""))
        published = "" if not source else f"{low:g}" if low == high else f"{low:g} to {high:g}"
        verdict = "" if low == high else "inside" if low <= value <= high else "OUTSIDE"
        print(f"{name:42}{value:8.3g}  {published:14} {unit_name:4}{verdict:8} {source}")

    print(f"\n{'Neighbours':50}{'Smallest gap, mm':>18}{'Shared volume, mm3':>20}")
    with ProcessPoolExecutor(2) as pool:
        jobs = [pool.submit(between, *names, side) for names in NEIGHBOURS]
        for names, job in zip(NEIGHBOURS, jobs, strict=True):
            gap, shared = job.result()
            print(f"{' and '.join(names):50}{gap:18.3f}{shared:20.3f}")


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else "right")
