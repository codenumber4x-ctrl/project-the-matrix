"""Take the ear and the hearing path of the brain out of the Z-Anatomy file. Runs inside Blender.

blender -b --factory-startup --offline-mode -Y Startup.blend -P export_ear.py -- FOLDER

Writes one binary STL per part, in metres, and `parts.json`. The inner ear is for non-commercial use only
(decision 0026), so FOLDER must not be the folder of the other parts, and stays private.
"""

import json
import re
import sys
from pathlib import Path

import bpy
import numpy as np

sys.path.insert(0, str(Path(__file__).parent))
from export_anatomy import file_name, triangles_of, write_stl  # noqa: E402

# From the attributions of Z-Anatomy. No source says where the eardrum, the small bones, and the auditory
# tube come from, so they are treated as if they belong to the inner-ear model.
INNER_EAR = "Anatomy of the Inner Ear - by University of Dundee School of Medicine - CC-BY-NC-SA 4.0"
OPEN = "Z-Anatomy - The libre 3D atlas of anatomy - CC-BY-SA 4.0"
SIDES = {"l": "left", "r": "right"}
PARTS = {
    "middle ear": (INNER_EAR, ["Tympanic membrane", "Malleus", "Incus", "Stapes", "Auditory tube"]),
    "inner ear": (INNER_EAR, ["Cochlea", "Vestibule"]),
    "bone": (OPEN, ["Temporal bone"]),
    # There is no "Cochlear nerve.r". The right one is a mesh without a side in its name, see below.
    "nerve": (OPEN, ["Cochlear nerve", "Vestibular nerve", "Vestibulocochlear nerve (VIII)"]),
    "brain": (OPEN, ["Anterior cochlear nucleus", "Posterior cochlear nucleus", "Inferior colliculus",
                     "Medial geniculate body", "Transverse temporal gyri"]),
}  # fmt: skip
OUTER_EAR = "Auricular region.g"  # holds all the patches of skin
OTHER_NAMES = {"Cochlear nerve.r": "Cochlear nerve"}  # it lies at the right cochlea, and has its origin
FAR_M = 0.003  # a label farther away from its part than this has no true place
MISSING = {
    "ear canal": r"(external )?(acoustic|auditory) (meatus|canal)|ear canal",
    "ligaments of the small bones": r"ligament of (malleus|incus|stapes)|annular ligament of stapes",
    "joints of the small bones": r"incudomalle|incudostap",
    "muscles of the small bones": r"tensor tympani|stapedius",
    "round window": r"round window|secondary tympanic",
    "membranes in the cochlea": r"basilar membrane|vestibular membrane|reissner|cochlear duct|tectorial",
    "organ of Corti and hair cells": r"organ of corti|spiral organ|hair cell",
    "superior olive": r"superior oliv",
    "lateral lemniscus": r"lateral lemniscus",
}


def wanted() -> list[tuple[str, str, str]]:
    """Name with its side, group, credit."""
    found = [(f"{name}.{side}", group, credit) for group, (credit, names) in PARTS.items() for name in names for side in "lr"]
    patches = [o.name for o in bpy.data.objects[OUTER_EAR].children if o.type == "MESH" and o.name[-2:] in (".l", ".r")]
    return [(name, "outer ear", OPEN) for name in sorted(patches)] + found


def marks_of(obj, graph, triangles: np.ndarray) -> dict[str, list[float]]:
    """Places that the atlas names on this part. Each label has a line of two points. One touches the part.

    The lines of the left side are hidden and have no place, so they are left out.
    """
    marks = {}
    for label in obj.children:
        for line in label.children:
            if label.type != "FONT" or line.type != "MESH" or len(line.data.vertices) != 2:
                continue
            shown = line.evaluated_get(graph).to_mesh()
            ends = [np.array(line.matrix_world @ v.co) for v in shown.vertices]
            gaps = [np.linalg.norm(triangles.reshape(-1, 3) - end, axis=1).min() for end in ends]
            if min(gaps) < FAR_M:
                marks[label.name.rsplit(".", 1)[0]] = [round(float(x), 7) for x in ends[int(np.argmin(gaps))]]
    return marks


def main(folder: Path) -> None:
    folder.mkdir(parents=True, exist_ok=True)
    graph = bpy.context.evaluated_depsgraph_get()
    parts = []
    for name, group, credit in wanted():
        obj = bpy.data.objects.get(OTHER_NAMES.get(name, name))
        if obj is None:
            raise SystemExit(f"{name} is not in this version of Z-Anatomy")
        if name in OTHER_NAMES:
            credit = INNER_EAR  # it shares the origin of the cochlea
        triangles = triangles_of(obj, graph)
        part = file_name(name)
        write_stl(folder / f"{part}.stl", triangles, credit.split(" - ")[0] + ", " + credit.split(" - ")[-1])
        parts.append({"id": part, "name": obj.name, "group": group, "side": SIDES[name[-1]], "file": f"{part}.stl",
                      "credit": credit, "marks": marks_of(obj, graph, triangles)})  # fmt: skip
    if len({p["id"] for p in parts}) != len(parts):
        raise SystemExit("Two parts have the same file name")
    names = [o.name for o in bpy.data.objects]
    missing = {part: [n for n in names if re.search(words, n, re.I)] for part, words in MISSING.items()}
    data = {"source": "Z-Anatomy", "licence": "Non-commercial. See the credit of each part", "unit": "m", "parts": parts,
            "missing": [part for part, found in missing.items() if not found],
            "look_again": {part: found for part, found in missing.items() if found}}  # fmt: skip
    (folder / "parts.json").write_text(json.dumps(data, indent=1), encoding="utf-8")
    print(f"{len(parts)} parts written. Not in the atlas: {', '.join(data['missing'])}")


if __name__ == "__main__":
    main(Path(sys.argv[sys.argv.index("--") + 1]))
