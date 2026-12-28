"""Meshes every bone and muscle of Z-Anatomy, one after another, on several cores.

pixi run matrix-python examples/mesh_body.py TARGET_FOLDER [CORES]

First run packaging/anatomy/fetch_z_anatomy.sh. A part that is already done is not done again, so the
run can be stopped and continued. TARGET_FOLDER/parts.csv holds one line for each part.
Meshes made from Z-Anatomy are CC BY-SA 4.0. Keep them outside this repository.
"""

import csv
import json
import os
import sys
from concurrent.futures import ProcessPoolExecutor, as_completed
from pathlib import Path

import matrix as mx

ANATOMY = Path(os.environ.get("MATRIX_ANATOMY", Path(__file__).parents[1] / ".anatomy")) / "z-anatomy"
COLUMNS = ["id", "name", "kind", "side", "state", "elements", "points", "worst_shape", "volume_ml", "volume_change",
           "largest_move_mm", "size_mm", "allowed_change_mm", "seconds", "remarks"]  # fmt: skip


def mesh_part(part: dict, target: Path, source: Path = ANATOMY) -> dict:
    row = {key: part[key] for key in COLUMNS if key in part}
    try:
        made = mx.mesh(source / part["file"], target / f"{part['id']}.msh", unit="m", limit="5 min")
    except mx.MatrixError as error:
        return row | {"state": error.code, "remarks": error.text}
    return row | {
        "state": "meshed",
        "elements": made.elements,
        "points": made.points,
        "worst_shape": f"{made.worst_shape:.4f}",
        "volume_ml": f"{made.volume_m3 * 1e6:.6g}",
        "volume_change": f"{made.volume_change:.6g}",
        "largest_move_mm": f"{made.largest_move_m * 1e3:.4g}",
        "size_mm": f"{made.size_m * 1e3:.4g}",
        "allowed_change_mm": f"{made.max_change_m * 1e3:.4g}",
        "seconds": f"{made.seconds:.1f}",
        "remarks": "; ".join(problem.text for problem in made.problems),
    }


def main(target: Path, cores: int) -> None:
    (target / "meshes").mkdir(parents=True, exist_ok=True)
    table = target / "parts.csv"
    done = set()
    if table.exists():
        with table.open(encoding="utf-8", newline="") as file:
            done = {row["id"] for row in csv.DictReader(file)}
    parts = [p for p in json.loads((ANATOMY / "parts.json").read_text(encoding="utf-8"))["parts"] if p["id"] not in done]
    with table.open("a", encoding="utf-8", newline="") as file, ProcessPoolExecutor(cores) as pool:
        writer = csv.DictWriter(file, COLUMNS, restval="")
        if not done:
            writer.writeheader()
        jobs = [pool.submit(mesh_part, part, target / "meshes") for part in parts]
        for count, job in enumerate(as_completed(jobs), 1):
            row = job.result()
            writer.writerow(row)
            file.flush()
            print(f"{count}/{len(parts)} {row['name']}: {row['state']}", flush=True)


if __name__ == "__main__":
    main(Path(sys.argv[1]), int(sys.argv[2]) if len(sys.argv) > 2 else 1)
