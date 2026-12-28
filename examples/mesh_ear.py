"""Meshes the ear shapes of Z-Anatomy, and stores each as a test case: shape, settings, mesh, and what came out.

pixi run matrix-python examples/mesh_ear.py TARGET_FOLDER [CORES]

First run packaging/anatomy/fetch_ear.sh. Takes about four minutes on two cores. Open patches of skin are
listed in the table, but have no inside to fill. The cochlea and the vestibule are open where they meet, and the
mesher closes them. The target is NON-COMMERCIAL and private, see docs/decisions/0026. Keep it outside this repository.
"""

import csv
import hashlib
import json
import os
import shutil
import sys
from concurrent.futures import ProcessPoolExecutor
from math import dist
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
import mesh_body  # noqa: E402

import matrix as mx  # noqa: E402

EAR = Path(os.environ.get("MATRIX_ANATOMY", Path(__file__).parents[1] / ".anatomy")) / "ear"
COLUMNS = ["id", "name", "group", "side", "credit", "grade", *mesh_body.COLUMNS[4:]]
OPEN_BUT_FILLED = ("cochlea", "vestibule")


def one_case(part: dict, target: Path) -> dict:
    shape = target / "shapes" / f"{part['id']}.stl"
    shutil.copyfile(EAR / part["file"], shape)
    skin = mx.check(shape, unit="m")
    if not skin.closed and part["id"][:-2] not in OPEN_BUT_FILLED:
        row = {key: part[key] for key in COLUMNS if key in part} | {
            "grade": "open",
            "state": "open",
            "remarks": "A patch of skin without an inside",
        }
    else:
        row = mesh_body.mesh_part(part, target / "meshes", EAR) | {"group": part["group"], "credit": part["credit"]}
        if row["state"] != "meshed":
            row["grade"] = "failed"
        else:
            row["grade"] = grade(row, dist(skin.low_m, skin.high_m) * 1e3) if skin.closed else "filled"
            if row["grade"] != "good" and skin.pieces > 1:
                row["grade"] = "joined"
    (target / "settings" / f"{part['id']}.yaml").write_text(settings_of(row), encoding="utf-8")
    return row


def grade(row: dict, diagonal_mm: float) -> str:
    """The parts are small, so the limits are shares of the diagonal, not millimetres. A part whose openings the
    mesher had to close is "filled" instead: there, the new skin lies far from the old rim, as it should. A part
    drawn as several pieces that overlap is "joined": the mesh fills the shared places once, so it is smaller.
    """
    volume, move = abs(float(row["volume_change"])), float(row["largest_move_mm"]) / diagonal_mm
    return "good" if volume <= 0.01 and move <= 0.005 else "changed" if volume <= 0.05 and move <= 0.05 else "damaged"


def settings_of(row: dict) -> str:
    """The same layout as the stored cases of the body."""
    lines = ["format: 1", f"case: {row['id']}", "", "part:", f"  name: {json.dumps(row['name'])}"]
    lines += [f"  group: {row['group']}", f"  side: {row['side']}", f"  file: ../shapes/{row['id']}.stl", "  units: m"]
    lines.append(f"  credit: {json.dumps(row['credit'])}")
    if row["state"] == "meshed":
        lines += [
            "",
            "mesh:",
            "  mesher: ftetwild",
            f"  size: {row['size_mm']} mm",
            f"  max_change: {row['allowed_change_mm']} mm",
            "  time: 5 min",
        ]
    lines += ["", "# The mesher makes a slightly different mesh each time. The stored one is the one to compare with."]
    lines += ["result:", f"  grade: {row['grade']}", f"  state: {row['state']}"]
    if row["state"] == "meshed":
        names = ("elements", "points", "worst_shape", "volume_ml", "volume_change", "largest_move_mm")
        lines += [f"  file: ../meshes/{row['id']}.msh", *(f"  {name}: {row[name]}" for name in names)]
    if row.get("remarks"):
        lines.append(f"  remarks: {json.dumps(row['remarks'])}")
    return "\n".join(lines) + "\n"


def fingerprints(target: Path) -> str:
    files = sorted(p for p in target.rglob("*") if p.is_file() and p.name != "SHA256SUMS")
    return "".join(f"{hashlib.sha256(p.read_bytes()).hexdigest()}  {p.relative_to(target).as_posix()}\n" for p in files)


def main(target: Path, cores: int) -> None:
    for folder in ("shapes", "settings", "meshes"):
        (target / folder).mkdir(parents=True)
    parts = json.loads((EAR / "parts.json").read_text(encoding="utf-8"))["parts"]
    with ProcessPoolExecutor(cores) as pool, (target / "parts.csv").open("w", encoding="utf-8", newline="") as file:
        writer = csv.DictWriter(file, COLUMNS, restval="")
        writer.writeheader()
        for part, row in zip(parts, pool.map(one_case, parts, [target] * len(parts)), strict=True):
            writer.writerow(row)
            print(f"{part['name']}: {row['grade']}", flush=True)
    (target / "SHA256SUMS").write_text(fingerprints(target), encoding="utf-8")


if __name__ == "__main__":
    main(Path(sys.argv[1]), int(sys.argv[2]) if len(sys.argv) > 2 else 1)
