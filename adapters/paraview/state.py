"""Does one job with ParaView, and writes what came out. Runs inside ParaView's own Python, without a window:
pvpython --force-offscreen-rendering state.py job.json answer.json"""

import json
import math
import os
import struct
import sys
import zlib
from difflib import get_close_matches

import paraview
from paraview import servermanager, simple

# The body stands upright: z is up, and its nose points to -y. From where the camera looks:
DIRECTIONS = {
    "front": (0, -1, 0), "back": (0, 1, 0), "left": (1, 0, 0), "right": (-1, 0, 0), "above": (0, 0, 1),
    "below": (0, 0, -1), "corner": (0.7, -1, 0.5),
}  # fmt: skip
BACKGROUNDS = {"light": ((1, 1, 1), (0.1, 0.1, 0.1)), "dark": ((0.09, 0.10, 0.12), (0.93, 0.93, 0.93))}
# Equal steps in value look like equal steps in colour, also for colour-blind people and in grey.
EVEN_COLOURS = {
    "viridis": "Viridis", "inferno": "Inferno", "grey": "Grayscale", "two sided": "Cool to Warm (Extended)",
}  # fmt: skip
SKINS_ONLY = ("stl", "ply", "obj", "vtp", "geo")
# All digits, and one file instead of several with random names
BETTER_STANDARDS = {ending: {"Precision": 15} for ending in ("csv", "tsv", "txt")} | {"gltf": {"InlineData": 1}}
TENSOR_PARTS = ("XX", "YY", "ZZ", "XY", "YZ", "XZ")


class JobError(Exception):
    def __init__(self, code: str, text: str, fix: str):
        super().__init__(text)
        self.problem = {"code": code, "text": text, "fix": fix}


def nearest(name: str, names) -> str:
    close = get_close_matches(name, [str(n) for n in names], n=3, cutoff=0.5)
    return f"Did you mean {', '.join(close)}?" if close else "Look in the list of functions and settings"


def open_file(path: str):
    if not os.path.exists(path):
        raise JobError("E-NOTFOUND", f"There is no file {path}", "Check the name")
    try:
        source = simple.OpenDataFile(path)
    except RuntimeError as error:
        raise JobError("E-READ", f"ParaView cannot read {path}: {error}", "Convert it to another format first") from None
    if source is None:
        raise JobError("E-READ", f"ParaView knows no reader for {path}", "Convert it to another format first")
    source.UpdatePipeline()
    info = source.GetDataInformation()
    if info.GetNumberOfPoints() + info.GetNumberOfRows() == 0:
        raise JobError("E-READ", f"{path} holds no points and no rows that ParaView can read", "Check that the file is complete")
    return source


def set_property(proxy, name: str, value) -> None:
    """By ParaView's own name. "SliceType.Origin" goes into a part. A path in place of an input is opened."""
    owner = proxy
    *parts, last = name.split(".")
    for part in parts:
        owner = getattr(owner, known_name(owner, part))
    last = known_name(owner, last)
    if isinstance(owner.GetProperty(last), servermanager.InputProperty) and isinstance(value, str):
        value = open_file(value)
    if isinstance(value, dict):
        if "type" in value:
            set_property(owner, last, value["type"])
        for key, one in value.items():
            if key != "type":
                set_property(getattr(owner, last), key, one)
        return
    try:
        setattr(owner, last, value)
    except (TypeError, ValueError, RuntimeError, AttributeError) as error:
        raise JobError("E-INPUT", f"{name} cannot be {value!r}: {error}", "Look at its type in the list of settings") from None


def known_name(proxy, name: str) -> str:
    names = list(proxy.ListProperties())
    if name in names or proxy.SMProxy.GetProperty(name):
        return name
    raise JobError("E-NOTFOUND", f"{proxy.GetXMLLabel() or proxy.GetXMLName()} has no setting {name}", nearest(name, names))


def set_all(proxy, values: dict) -> None:
    for name, value in values.items():
        set_property(proxy, name, value)


def arrays_of(source) -> list[dict]:
    found = []
    info = source.GetDataInformation().DataInformation
    for place, data in (("point", info.GetPointDataInformation()), ("element", info.GetCellDataInformation()),
                        ("whole", info.GetFieldDataInformation()), ("row", info.GetRowDataInformation())):  # fmt: skip
        for i in range(data.GetNumberOfArrays() if data else 0):
            one = data.GetArrayInformation(i)
            low, high = one.GetComponentRange(-1 if one.GetNumberOfComponents() > 1 else 0)
            numbers = math.isfinite(low) and math.isfinite(high) and low <= high
            found.append({"name": one.GetName(), "on": place, "width": one.GetNumberOfComponents(),
                          "smallest": low if numbers else None, "largest": high if numbers else None})  # fmt: skip
    return found


def facts(source) -> dict:
    source.UpdatePipeline()
    info = source.GetDataInformation()
    box = list(info.GetBounds())
    times = getattr(source, "TimestepValues", None)
    times = [float(t) for t in times] if times is not None and hasattr(times, "__len__") else []
    return {
        "kind": info.GetPrettyDataTypeString(), "points": info.GetNumberOfPoints(), "elements": info.GetNumberOfCells(),
        "rows": info.GetNumberOfRows(), "box": box if box[0] <= box[1] else None, "times": times, "fields": arrays_of(source),
    }  # fmt: skip


def make(name: str, values: dict, **inputs):
    """A source, reader, or filter, by ParaView's name."""
    try:
        proxy = getattr(simple, name)(**inputs)
    except (AttributeError, RuntimeError, TypeError) as error:
        raise JobError("E-TOOL", f"ParaView could not make {name}: {error}", "Check that it fits this kind of data") from None
    set_all(proxy, values)
    return proxy


def has_writer(source, ending: str) -> bool:
    """Whether one of ParaView's data writers, not only an exporter of pictures, fits this data."""
    writers = servermanager.vtkSMProxyManager.GetProxyManager().GetWriterFactory()
    if writers.GetNumberOfRegisteredPrototypes() == 0:
        writers.UpdateAvailableWriters()
    source.UpdatePipeline()
    return f"*.{ending})" in writers.GetSupportedFileTypes(source.SMProxy, source.Port).replace(" ", ")")


def show_all(source):
    view = simple.GetActiveViewOrCreate("RenderView")
    simple.Show(source, view)
    view.ResetCamera()
    simple.Render(view)
    return view


def write(source, target: str, values: dict) -> list[str]:
    """Chooses among ParaView's writers and exporters by the ending. Says what it had to change."""
    ending = os.path.splitext(target)[1].lstrip(".").lower()
    changed = []
    if ending in SKINS_ONLY and not has_writer(source, ending):
        source = simple.Triangulate(Input=simple.ExtractSurface(Input=source))
        changed.append("Only the skin was written, because this format cannot hold the inside")
    values = BETTER_STANDARDS.get(ending, {}) | values
    try:
        if has_writer(source, ending):
            simple.SaveData(target, proxy=source, **values)
            return changed
        simple.ExportView(target, view=show_all(source), **values)
    except (RuntimeError, TypeError, AttributeError, ValueError) as error:
        raise JobError("E-EXPORT", f"ParaView could not write .{ending} from this data: {error}",
                       "Choose another ending or other settings. The list of ParaView's writers shows both") from None  # fmt: skip
    return [*changed, "Only what can be seen was written, because this format holds a scene"]


def do_call(job: dict) -> dict:
    kind, name, values, target = job["kind"], job["function"], job["values"], job["target"]
    if kind in ("writer", "exporter"):
        source = open_file(job["source"])
        tool = servermanager._getPyProxy(servermanager.CreateProxy(job["group"], job["also"]))
        if kind == "writer":
            tool.Input = source
        else:
            tool.SetView(show_all(source))
        tool.FileName = target
        set_all(tool, values)
        tool.UpdatePipeline() if kind == "writer" else tool.Write()
        return {}
    if kind == "reader":
        made = make(name, {})
        set_property(made, "FileNames" if made.SMProxy.GetProperty("FileNames") else "FileName", job["source"])
        set_all(made, values)
    elif kind == "filter":
        made = make(name, values, Input=open_file(job["source"]))
    else:
        made = make(name, values)
    made.UpdatePipeline()
    answer = facts(made)
    if target:
        answer["changed"] = write(made, target, {})
    return answer


def do_export(job: dict) -> dict:
    source = open_file(job["source"])
    return {"changed": write(source, job["target"], job["values"])}


def do_look(job: dict) -> dict:
    return facts(open_file(job["source"]))


def chosen_field(source, name: str) -> dict:
    fields = [f for f in arrays_of(source) if f["on"] in ("point", "element") and f["largest"] is not None]
    for one in fields:
        if one["name"] == name or one["name"].split(" (")[0] == name:
            return one
    raise JobError("E-NOTFOUND", f"There is no field {name}", nearest(name, [f["name"] for f in fields]))


def colour_by(source, display, view, job: dict, ink) -> dict:
    field = chosen_field(source, job["field"])
    place = "POINTS" if field["on"] == "point" else "CELLS"
    part = job.get("part") or ("Magnitude" if field["width"] == 3 else None)
    if field["width"] > 3 and part not in TENSOR_PARTS:
        raise JobError("E-INPUT", f"{field['name']} has {field['width']} numbers", f"Choose the part: {', '.join(TENSOR_PARTS)}")
    simple.ColorBy(display, (place, field["name"], part) if part else (place, field["name"]))
    colours = simple.GetColorTransferFunction(field["name"])
    wanted = job.get("colours", "viridis")
    known = simple.ListColorPresetNames()
    if EVEN_COLOURS.get(wanted, wanted) not in known:
        raise JobError("E-NOTFOUND", f"There are no colours {wanted}", nearest(wanted, [*EVEN_COLOURS, *known]))
    colours.ApplyPreset(EVEN_COLOURS.get(wanted, wanted), True)
    if job.get("limits"):
        colours.RescaleTransferFunction(*job["limits"])
    else:
        display.RescaleTransferFunctionToDataRange(False, True)
    bar = simple.GetScalarBar(colours, view)
    bar.Title, bar.ComponentTitle = field["name"], part if part and part != "Magnitude" else ""
    bar.TitleColor = bar.LabelColor = ink
    bar.TitleFontSize = bar.LabelFontSize = max(10, view.ViewSize[1] // 45)
    bar.ScalarBarLength, bar.ScalarBarThickness = 0.5, max(10, view.ViewSize[1] // 45)
    bar.HorizontalTitle = 1
    bar.AutomaticLabelFormat = 0
    bar.LabelFormat = bar.RangeLabelFormat = "{:.3g}"
    bar.WindowLocation, bar.Position = "Any Location", [0.72, 0.25]
    display.SetScalarBarVisibility(view, True)
    return field | {"limits": [colours.RGBPoints[0], colours.RGBPoints[-4]]}


def look_from(view, direction: str | list) -> None:
    where = DIRECTIONS.get(direction) if isinstance(direction, str) else direction
    if where is None or len(where) != 3 or not any(where):
        raise JobError("E-INPUT", f"{direction} is no direction to look from", f"Use {', '.join(DIRECTIONS)}, or three numbers")
    view.CameraFocalPoint = [0, 0, 0]
    view.CameraPosition = list(where)
    along_z = where[0] == 0 and where[1] == 0
    view.CameraViewUp = [0, 1, 0] if along_z else [0, 0, 1]
    view.ResetCamera(True, 0.8)


def add_text(view, words: str, place: list[float], ink):
    text = simple.Show(simple.Text(Text=words), view)
    text.WindowLocation, text.Position = "Any Location", place
    text.Color, text.FontSize = ink, max(8, view.ViewSize[1] // 50)
    return text


def add_scale_bar(view, ink) -> float:
    """A line below the shape, 1, 2, or 5 times a power of ten long, and at most a fifth of the picture."""
    camera = view.GetActiveCamera()
    up, ahead = camera.GetViewUp(), camera.GetDirectionOfProjection()
    right = [ahead[(i + 1) % 3] * up[(i + 2) % 3] - ahead[(i + 2) % 3] * up[(i + 1) % 3] for i in range(3)]
    size = math.sqrt(sum(one * one for one in right))
    right = [one / size for one in right]
    up = [right[(i + 1) % 3] * ahead[(i + 2) % 3] - right[(i + 2) % 3] * ahead[(i + 1) % 3] for i in range(3)]
    half = view.CameraParallelScale  # of the height, in metres
    longest = 0.4 * half * view.ViewSize[0] / view.ViewSize[1]
    ten = 10.0 ** math.floor(math.log10(longest))
    length = max(step * ten for step in (1, 2, 5) if step * ten <= longest)
    middle = [view.CameraFocalPoint[i] - 0.9 * half * up[i] for i in range(3)]
    ends = [[middle[i] + side * length / 2 * right[i] for i in range(3)] for side in (-1, 1)]
    line = simple.Show(simple.Line(Point1=ends[0], Point2=ends[1], Resolution=1), view)
    line.DiffuseColor = line.AmbientColor = ink
    line.Ambient, line.Diffuse, line.LineWidth = 1, 0, max(2, view.ViewSize[1] // 200)
    label = f"{length:g} m" if length >= 1 else f"{length * 1000:g} mm" if length >= 1e-3 else f"{length * 1e6:g} um"
    add_text(view, label, [0.5, 0.035], ink).WindowLocation = "Lower Center"
    return length


def do_picture(job: dict) -> dict:
    source = shown = open_file(job["source"])
    if job.get("time") is not None:
        simple.GetAnimationScene().AnimationTime = job["time"]
        source.UpdatePipeline(job["time"])
    moved = job.get("moved", 1.0)
    movement = next((f for f in arrays_of(source) if f["on"] == "point" and f["name"].startswith("movement")), None)
    if movement and moved:
        shown = simple.WarpByVector(Input=source, Vectors=["POINTS", movement["name"]], ScaleFactor=moved)
    view = simple.CreateView("RenderView", ViewSize=job["size"])
    simple.SetActiveView(view)
    paper, ink = BACKGROUNDS[job["background"]]
    view.UseColorPaletteForBackground, view.Background = 0, paper
    view.OrientationAxesLabelColor = view.OrientationAxesOutlineColor = ink
    view.CameraParallelProjection = 1  # one scale bar is true for all of the picture only without perspective
    display = simple.Show(shown, view)
    answer = {"moved": moved if movement else 0}
    if job.get("field"):
        answer["field"] = colour_by(shown, display, view, job, ink)
    if answer["moved"] not in (0, 1):
        add_text(view, f"Movement shown {moved:g} times", [0.05, 0.93], ink)
    set_all(display, job.get("display", {}))
    set_all(view, job.get("view", {}))
    look_from(view, job["direction"])
    answer["scale_bar_m"] = add_scale_bar(view, ink)
    simple.Render(view)
    simple.SaveScreenshot(job["target"], view, ImageResolution=job["size"])
    if job["target"].lower().endswith(".png") and job.get("run"):
        stamp(job["target"], job["run"])
    if job.get("state"):
        simple.SaveState(job["state"])
    return answer


def stamp(path: str, run: str) -> None:
    """Puts the run's ID inside the picture, so that it can be traced after it was sent on."""
    with open(path, "rb") as file:
        data = file.read()
    text = b"tEXt" + b"run\0" + run.encode("latin-1", "replace")
    chunk = struct.pack(">I", len(text) - 4) + text + struct.pack(">I", zlib.crc32(text))
    after_header = 8 + 25  # the signature, and the first chunk, which always has this length
    with open(path, "wb") as file:
        file.write(data[:after_header] + chunk + data[after_header:])


def files_beside(target: str) -> set[str]:
    folder = os.path.dirname(target)
    return {os.path.join(folder, name) for name in os.listdir(folder)} if target else set()


def do_moments(job: dict) -> dict:
    import moments  # it needs this file too

    return moments.do_moments(job)


JOBS = {"call": do_call, "export": do_export, "look": do_look, "picture": do_picture, "moments": do_moments}

if __name__ == "__main__":
    sys.modules["state"] = sys.modules["__main__"]  # one JobError for both files
    with open(sys.argv[1], encoding="utf-8") as file:
        wanted = json.load(file)
    simple._DisableFirstRenderCameraReset()
    before = files_beside(wanted["target"])
    try:
        result = JOBS[wanted["job"]](wanted) | {"version": paraview.__version__}
        # Some formats need more than one file.
        result["files"] = sorted({wanted["target"]} | (files_beside(wanted["target"]) - before)) if wanted["target"] else []
    except JobError as error:
        result = {"problem": error.problem}
    with open(sys.argv[2], "w", encoding="utf-8") as file:
        json.dump(result, file, allow_nan=False)
