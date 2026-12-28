"""The skin of a result at some moments, moved, and with the colours of a value, as .ply files in metres."""

import os

import numpy as np
from state import EVEN_COLOURS, TENSOR_PARTS, JobError, arrays_of, chosen_field, nearest, open_file
from paraview import servermanager, simple
from vtkmodules.util.numpy_support import vtk_to_numpy

STEPS = 1024  # of the colours


def colour_table(name: str) -> np.ndarray:
    """Shares of light, not numbers of a screen."""
    known = simple.ListColorPresetNames()
    if EVEN_COLOURS.get(name, name) not in known:
        raise JobError("E-NOTFOUND", f"There are no colours {name}", nearest(name, [*EVEN_COLOURS, *known]))
    colours = simple.GetColorTransferFunction("matrix_moments")
    colours.ApplyPreset(EVEN_COLOURS.get(name, name), True)
    colours.RescaleTransferFunction(0.0, 1.0)
    colours.UpdateVTKObjects()
    table, one = np.zeros((STEPS, 3)), [0.0, 0.0, 0.0]
    for i in range(STEPS):
        colours.GetClientSideObject().GetColor(i / (STEPS - 1), one)
        table[i] = one
    return np.where(table <= 0.04045, table / 12.92, ((table + 0.055) / 1.055) ** 2.4)


def numbers(skin, field: dict, part: str) -> np.ndarray:
    rows = vtk_to_numpy(skin.GetPointData().GetArray(field["name"])).astype(float)
    if rows.ndim == 1:
        return rows
    if part and part.upper() in ("X", "Y", "Z") and field["width"] == 3:
        return rows[:, "XYZ".index(part.upper())]
    if part and part.upper() in TENSOR_PARTS and field["width"] == 6:
        return rows[:, TENSOR_PARTS.index(part.upper())]
    if field["width"] == 3 and part.lower() in ("", "size", "magnitude"):
        return np.linalg.norm(rows, axis=1)
    raise JobError("E-INPUT", f"{field['name']} has {field['width']} numbers, and no part {part!r}",
                   f"Choose the part: {', '.join(TENSOR_PARTS if field['width'] == 6 else ('x', 'y', 'z', 'size'))}")  # fmt: skip


def write_ply(path: str, points: np.ndarray, triangles: np.ndarray, colours: np.ndarray | None) -> None:
    names = ["x", "y", "z"] + (["r", "g", "b"] if colours is not None else [])
    head = ["ply", "format binary_little_endian 1.0", f"element vertex {len(points)}",
            *(f"property float {name}" for name in names), f"element face {len(triangles)}",
            "property list uchar int vertex_indices", "end_header"]  # fmt: skip
    rows = points if colours is None else np.hstack([points, colours])
    faces = np.zeros(len(triangles), dtype=[("count", "u1"), ("points", "<i4", 3)])
    faces["count"], faces["points"] = 3, triangles
    with open(path, "wb") as file:
        file.write(("\n".join(head) + "\n").encode() + rows.astype("<f4").tobytes() + faces.tobytes())


def do_moments(job: dict) -> dict:
    source = open_file(job["source"])
    saved = getattr(source, "TimestepValues", None)
    saved = [float(t) for t in saved] if saved is not None and hasattr(saved, "__len__") else []
    wanted = job["times"] or [saved[-1] if saved else 0.0]
    for time in wanted:
        if saved and not saved[0] - 1e-9 <= time <= saved[-1] + 1e-9:
            raise JobError("E-INPUT", f"The run has no moment {time:g} s", f"Give a time from {saved[0]:g} to {saved[-1]:g} s")
    movement = next((f for f in arrays_of(source) if f["on"] == "point" and f["name"].startswith("movement")), None)
    field = chosen_field(source, job["field"]) if job["field"] else None
    shown = simple.TemporalInterpolator(Input=source) if len(saved) > 1 else source
    if field and field["on"] == "element":
        shown = simple.CellDatatoPointData(Input=shown)
    shown = simple.Triangulate(Input=simple.ExtractSurface(Input=shown))

    skins = []
    for time in wanted:
        shown.UpdatePipeline(time)
        skin = servermanager.Fetch(shown)
        points = vtk_to_numpy(skin.GetPoints().GetData()).astype(float)
        if movement:
            points = points + job["moved"] * vtk_to_numpy(skin.GetPointData().GetArray(movement["name"]))
        triangles = vtk_to_numpy(skin.GetPolys().GetConnectivityArray()).reshape(-1, 3).copy()
        skins.append((points, triangles, numbers(skin, field, job["part"]) if field else None))

    limits, table = job.get("limits"), None
    if field:
        limits = limits or [min(float(v.min()) for *_, v in skins), max(float(v.max()) for *_, v in skins)]
        table = colour_table(job["colours"])
    made = []
    for number, (points, triangles, values) in enumerate(skins):
        colours = None
        if field:
            share = (values - limits[0]) / ((limits[1] - limits[0]) or 1.0)
            colours = table[np.rint(np.clip(share, 0, 1) * (STEPS - 1)).astype(int)]
        path = os.path.join(job["folder"], f"skin-{number + 1:04d}.ply")
        write_ply(path, points, triangles, colours)
        made.append({"time_s": wanted[number] if saved else None, "file": path, "low": points.min(axis=0).tolist(),
                     "high": points.max(axis=0).tolist()})  # fmt: skip
    return {"moments": made, "field": field["name"] if field else None, "limits": limits, "moved": job["moved"] if movement else 0}
