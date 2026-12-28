"""Take the bones and muscles out of the Z-Anatomy file. Runs inside Blender.

blender -b --factory-startup -Y Startup.blend -P export_anatomy.py -- FOLDER

Writes one binary STL per part, in metres, and `parts.json`. `-Y` keeps scripts stored in the
model file from running. The shapes are CC BY-SA 4.0: keep FOLDER outside this repository.
"""

import json
import re
import struct
import sys
from pathlib import Path

import bpy
import numpy as np

SYSTEMS = {"1: Skeletal system": "bone", "4: Muscular system": "muscle"}
# These models are for non-commercial use only, so they are never taken.
FORBIDDEN = re.compile(r"kidney|renal|cochlea|labyrinth|semicircular|vestibul|inner ear", re.I)
PATCH = re.compile(r"\.(or|ol|er|el)(\.\d+)?$")  # small sheets that mark where a muscle attaches


def file_name(name: str) -> str:
    return re.sub(r"[^a-z0-9]+", "-", name.lower()).strip("-")


def triangles_of(obj, graph) -> np.ndarray:
    shown = obj.evaluated_get(graph)
    mesh = shown.to_mesh()
    mesh.calc_loop_triangles()
    points = np.empty(len(mesh.vertices) * 3, dtype=np.float32)
    mesh.vertices.foreach_get("co", points)
    corners = np.empty(len(mesh.loop_triangles) * 3, dtype=np.int32)
    mesh.loop_triangles.foreach_get("vertices", corners)
    shown.to_mesh_clear()
    matrix = np.array(obj.matrix_world)
    world = points.reshape(-1, 3).astype(float) @ matrix[:3, :3].T + matrix[:3, 3]
    corners = corners.reshape(-1, 3)
    if np.linalg.det(matrix[:3, :3]) < 0:  # a mirrored part would come out inside out
        corners = corners[:, ::-1]
    return world[corners]


def write_stl(path: Path, triangles: np.ndarray, credit: str = "Z-Anatomy, CC BY-SA 4.0") -> None:
    record = np.zeros(len(triangles), dtype=[("n", "<f4", 3), ("p", "<f4", (3, 3)), ("a", "<u2")])
    record["p"] = triangles
    path.write_bytes(credit.encode().ljust(80) + struct.pack("<I", len(triangles)) + record.tobytes())


def main(folder: Path) -> None:
    folder.mkdir(parents=True, exist_ok=True)
    graph = bpy.context.evaluated_depsgraph_get()
    parts, skipped, used = [], [], set()
    for collection, kind in SYSTEMS.items():
        for obj in sorted(bpy.data.collections[collection].all_objects, key=lambda o: o.name):
            if obj.type != "MESH" or PATCH.search(obj.name) or obj.name in used:
                continue
            used.add(obj.name)
            if FORBIDDEN.search(obj.name):
                skipped.append({"name": obj.name, "reason": "non-commercial licence"})
                continue
            triangles = triangles_of(obj, graph)
            if len(triangles) < 50:
                skipped.append({"name": obj.name, "reason": "fewer than 50 triangles"})
                continue
            name = file_name(obj.name)
            write_stl(folder / f"{name}.stl", triangles)
            side = {"r": "right", "l": "left"}.get(obj.name.rsplit(".", 1)[-1], "middle")
            parts.append({"id": name, "name": obj.name, "kind": kind, "side": side, "file": f"{name}.stl"})
    if len({p["id"] for p in parts}) != len(parts):
        raise SystemExit("Two parts have the same file name")
    data = {"source": "Z-Anatomy", "licence": "CC BY-SA 4.0", "unit": "m", "parts": parts, "skipped": skipped}
    (folder / "parts.json").write_text(json.dumps(data, indent=1), encoding="utf-8")
    print(f"{len(parts)} parts written, {len(skipped)} left out")


if __name__ == "__main__":  # export_ear.py uses the functions above
    main(Path(sys.argv[sys.argv.index("--") + 1]))
