"""Projects: arm = mx.open("arm.matrix"), then arm["biceps"], arm.studies["lift"].run(), and arm.undo()."""

import re
from collections.abc import Iterator, MutableMapping
from pathlib import Path
from typing import Any

import yaml

from matrix import _core
from matrix.commands import Commands, Say, current_session, finished, keep_session
from matrix.errors import MatrixError, Problem
from matrix.results import Run


def names_of(places: Any) -> Any:
    """Studies speak of regions and parts by their names."""
    if isinstance(places, (list, tuple)):
        return [names_of(one) for one in places]
    return getattr(places, "name", places)


class Item(Commands):
    """One thing of a project. Any value of it can be read and changed: lift["steps[1].end_time"] = "2 s", or
    femur.source = "a scan"."""

    def __init__(self, project: "Project", id: str):
        Commands.__init__(self, project._session)
        self._project, self._id = project, id

    def __repr__(self) -> str:
        return f"<{self.kind} {self.name}>"

    @property
    def _facts(self) -> dict:
        return self._session.find(self._id)

    id = property(lambda self: self._id)
    kind = property(lambda self: self._facts["kind"])
    state = property(lambda self: self._facts["state"])
    note = property(lambda self: self._facts["note"])

    @property
    def file(self) -> Path:
        return self._project.folder / self._facts["file"]

    @property
    def name(self) -> str:
        return self._facts["name"]

    @name.setter
    def name(self, name: str) -> None:
        self.rename(name)

    @property
    def suppressed(self) -> bool:
        return self._facts["suppressed"]

    @suppressed.setter
    def suppressed(self, on: bool) -> None:
        self._do("SuppressItem", item=self._id, on=on)

    @property
    def tags(self) -> list[str]:
        return self._facts["tags"]

    @tags.setter
    def tags(self, tags: list[str]) -> None:
        self._do("TagItem", item=self._id, tags=list(tags))

    @property
    def values(self) -> dict:
        """All that is written about it: its own file, or its entry in the project."""
        facts = self._facts
        if facts["file"].endswith(".yaml"):
            return yaml.safe_load(self._session.text(facts["file"]))
        return facts["settings"]

    def __getitem__(self, address: str) -> Any:
        value = self.values
        for step in re.findall(r"[^.\[\]]+", address):
            value = value[int(step) if isinstance(value, list) else step]
        return value

    def __setitem__(self, address: str, value: Any) -> None:
        self._do("SetValue", item=self._id, name=address, value=value)

    def __getattr__(self, name: str) -> Any:
        if not name.startswith("_") and name in self.values:
            return self.values[name]
        raise AttributeError(f"{type(self).__name__} has no {name}")

    def __setattr__(self, name: str, value: Any) -> None:
        if name.startswith("_") or hasattr(type(self), name):
            super().__setattr__(name, value)
        else:
            self[name] = value

    def rename(self, name: str) -> None:
        """Also where studies speak of it."""
        self._do("RenameItem", item=self._id, name=name)

    def duplicate(self, name: str | None = None) -> "Item":
        return self._project[self._do("DuplicateItem", item=self._id, name=name)["id"]]

    def delete(self) -> None:
        """Files stay on the disk, and undo brings it back."""
        self._do("DeleteItem", item=self._id)

    def comment(self, text: str, time: str | None = None, show: bool = False) -> None:
        self._do("AddComment", item=self._id, text=text, time=time, show=show)


class Part(Item):
    """A bone, a muscle, or another body."""

    @property
    def material(self) -> str | None:
        id = self.values.get("material")
        return self._project[id].name if id else None

    @material.setter
    def material(self, name: str) -> None:
        self._do("SetMaterial", region=self._id, material=name)

    def refresh(self) -> bool:
        """Reads the original file again. False if it has not changed."""
        return self._do("RefreshFile", item=self._id)["changed"]

    def repair(self, **limits: Any) -> dict:
        """Every change that was made: femur.repair(largest_hole="5 mm")."""
        return self._do("RepairGeometry", parts=[self._id], **limits)["parts"][0]

    def mesh(self, **settings: Any) -> "Mesh":
        """femur.mesh(size="2 mm", max_change="0.2 mm", cores=2)"""
        return self._project[self._do("GenerateMesh", parts=[self._id], **settings)["meshes"][0]["item"]]

    def import_mesh(self, path: str | Path, units: str | None = None) -> "Mesh":
        return self._project[self._do("ImportMesh", part=self._id, path=path, units=units)["item"]]

    def make_fibres(self, start: str, end: str) -> dict:
        """Directions of a meshed muscle: biceps.make_fibres("0:0.25", "0.72:1")."""
        return self._do("MakeFibres", muscle=self._id, start=start, end=end)

    def name_region(self, name: str, rules: Any, kind: str = "faces") -> "Region":
        """femur.name_region("knee", {"by": "side", "direction": [0, 0, -1], "angle": "30 deg"})"""
        return self._project[self._do("NameRegion", part=self._id, name=name, faces=rules, kind=kind)["item"]]

    def export(self, path: str | Path, **settings: Any) -> dict:
        """Writes the shape, or for a format of solids the mesh. Gives what the format cannot hold."""
        return self._do("ExportItem", item=self._id, target=path, **settings)


class Mesh(Item):
    make_fibres, export = Part.make_fibres, Part.export

    def again(self, **settings: Any) -> "Mesh":
        """Meshes its skin with other settings: mesh.again(size="1 mm")."""
        self._do("MeshAgain", mesh=self._id, **settings)
        return self


class Region(Item):
    """A named place on a part. It stays when the part is meshed again."""

    def measure(self) -> dict:
        """Its size and place on the newest mesh of its part."""
        return self._do("MeasureRegion", region=self._id)


class Study(Item):
    def add_part(self, part: Item | str, **settings: Any) -> None:
        """press.add_part("tibia", rigid=True)"""
        self._do("AddPart", study=self._id, part=getattr(part, "id", part), **settings)

    def add_condition(self, kind: str, region: Any, value: Any = None, **settings: Any) -> None:
        """press.add_condition("load", "hip", ["0 N", "0 N", "-700 N"], over_time="ramp")"""
        self._do("AddCondition", study=self._id, kind=kind, region=names_of(region), value=value, **settings)

    def add_contact(self, a: Item | str, b: Item | str, kind: str = "sliding", **settings: Any) -> None:
        self._do("AddContact", study=self._id, a=getattr(a, "id", a), b=getattr(b, "id", b), kind=kind, **settings)

    def add_physics(self, feature: str, region: Any = None, values: dict | None = None, **settings: Any) -> None:
        """Any feature of the solver: press.add_physics("load/pressure", "hip", {"pressure": "5 kPa"})"""
        self._do("AddPhysics", study=self._id, feature=feature, region=names_of(region), values=values, **settings)

    def add_step(self, name: str, **settings: Any) -> None:
        self._do("AddStep", study=self._id, name=name, **settings)

    def set_curve(self, name: str, points: Any, shape: str | None = None) -> None:
        """press.set_curve("ramp", [["0 s", 0], ["1 s", 1]])"""
        self._do("SetCurve", study=self._id, name=name, points=points, shape=shape)

    def choose_outputs(self, values: list[str] | None = None, **when: Any) -> None:
        """press.choose_outputs(["movement", "stress"], every="0.1 s")"""
        self._do("ChooseOutputs", study=self._id, values=values, **when)

    def check(self) -> list[Problem]:
        """Finds problems, solves nothing."""
        return [Problem(**one) for one in self._do("CheckStudy", study=self._id)["problems"]]

    def run(self, say: Say | None = None, wait: bool = True, **settings: Any) -> "ProjectRun":
        """lift.run(cores=4, say=print). Without waiting, the run goes on by itself, also when Python ends."""
        run = self._do("RunStudy", _say=say, study=self._id, wait=wait, **settings)
        return self._project[finished(run)["run"]]


class ProjectRun(Item, Run):
    """A run of a project, finished or not."""

    def __init__(self, project: "Project", id: str):
        Item.__init__(self, project, id)
        self._folder = self.file

    _name = property(lambda self: self._id)
    __repr__ = Item.__repr__
    __getitem__ = Run.__getitem__

    def resume(self, say: Say | None = None, wait: bool = True) -> "ProjectRun":
        """Goes on with a run that was stopped, from its last saved moment."""
        finished(self._do("ResumeRun", _say=say, run=self._id, wait=wait))
        return self._project[self._id]


class Camera(Item):
    """Place, lens, lights, and looks for pictures: front["camera.focal_length"] = "85 mm"."""

    def add_light(self, kind: str, **settings: Any) -> None:
        """front.add_light("area", place=["1 m", "-1 m", "2 m"], strength=2)"""
        self._do("AddLight", camera=self._id, kind=kind, **settings)

    def check(self, run: Item | None = None) -> list[Problem]:
        """What would stop a picture, and what its renderer cannot do."""
        found = self._do("CheckCamera", camera=self._id, run=run and run.id)["problems"]
        return [Problem(**one) for one in found]

    def render(self, run: Item | None = None, say: Say | None = None, **settings: Any) -> "Picture":
        """front.render(lift.run(), time="0.5 s", rays=256). Without a run, the parts as they are."""
        return self._project[self._do("RenderImage", _say=say, camera=self._id, run=run and run.id, **settings)["item"]]

    def film(self, run: Item | None = None, say: Say | None = None, **settings: Any) -> "Picture":
        """Pictures over the time of a run, or along the path of the camera: front.film(run, every="0.1 s")."""
        return self._project[self._do("RenderAnimation", _say=say, camera=self._id, run=run and run.id, **settings)["item"]]


class Picture(Item):
    """One finished picture, or a series."""

    @property
    def files(self) -> list[Path]:
        return sorted(self.file.glob("picture*.png"))


KINDS = {"camera": Camera, "picture": Picture, "part": Part, "mesh": Mesh, "region": Region, "study": Study, "run": ProjectRun}


class Items:
    """All of one kind: arm.studies["lift"], len(arm.parts), and for part in arm.parts."""

    def __init__(self, project: "Project", kind: str):
        self._project, self._kind = project, kind

    def __repr__(self) -> str:
        return repr(list(self))

    def __iter__(self) -> Iterator[Any]:
        return iter([self._project[one["id"]] for one in self._project._session.items() if one["kind"] == self._kind])

    def __len__(self) -> int:
        return len(list(iter(self)))

    def __contains__(self, name: object) -> bool:
        return any(name in (one.id, one.name) for one in self)

    def __getitem__(self, name: str) -> Any:
        found = self._project[name]
        if found.kind != self._kind:
            raise MatrixError("E-NOTFOUND", f"{name} is a {found.kind}, not a {self._kind}", "Choose another item")
        return found


class Parameters(MutableMapping, Commands):
    """Values with a name, for any field: arm.parameters["hand_load"] = "20 N"."""

    @property
    def _all(self) -> dict:
        return self._session.settings().get("parameters", {})

    def __getitem__(self, name: str) -> Any:
        return self._all[name]["value"]

    def __setitem__(self, name: str, value: Any) -> None:
        self._do("SetParameter", name=name, value=value)

    def __delitem__(self, name: str) -> None:
        self._do("DeleteItem", item=f"project.parameters.{name}")

    def __iter__(self) -> Iterator[str]:
        return iter(self._all)

    def __len__(self) -> int:
        return len(self._all)

    def __repr__(self) -> str:
        return repr(dict(self))

    def load(self, table: str | Path) -> None:
        """From a .csv file with the columns name, value, unit, and meaning."""
        self._do("SetParameter", table=table)


class ProjectSettings(Commands):
    """What is written about the project: arm.settings.author = "Ada"."""

    def __getattr__(self, name: str) -> Any:
        if name.startswith("_"):
            raise AttributeError(name)
        return self._session.settings().get(name)

    def __setattr__(self, name: str, value: Any) -> None:
        if name.startswith("_"):
            super().__setattr__(name, value)
        else:
            self._do("SetProjectSettings", **{name: value})

    def __repr__(self) -> str:
        return repr(self._session.settings())


class Project(Commands):
    """An open project. Every change is saved at once and can be undone, as in the window."""

    def __repr__(self) -> str:
        return f"<project {self.folder.name}>"

    def __enter__(self) -> "Project":
        return self

    def __exit__(self, *error: object) -> None:
        self.close()

    def __getitem__(self, name: str) -> Any:
        """An item by its name or ID: arm["biceps"]."""
        found = self._session.find(name)
        return KINDS.get(found["kind"], Item)(self, found["id"])

    parts = property(lambda self: Items(self, "part"))
    meshes = property(lambda self: Items(self, "mesh"))
    regions = property(lambda self: Items(self, "region"))
    materials = property(lambda self: Items(self, "material"))
    studies = property(lambda self: Items(self, "study"))
    runs = property(lambda self: Items(self, "run"))
    cameras = property(lambda self: Items(self, "camera"))
    pictures = property(lambda self: Items(self, "picture"))
    parameters = property(lambda self: Parameters(self._session))

    @property
    def settings(self) -> ProjectSettings:
        return ProjectSettings(self._session)

    @property
    def folder(self) -> Path:
        return self._session.folder

    @property
    def is_open(self) -> bool:
        return self._session.is_open

    @property
    def problems(self) -> list[Problem]:
        return self._session.problems()

    def execute(self, command: str, inputs: dict | None = None, progress: Any = None) -> tuple[dict, list[Problem]]:
        """Any command by its name, as the window shows it. Gives the answer and the warnings."""
        return self._session.execute(command, inputs, progress)

    def undo(self, steps: int = 1) -> None:
        self._session.undo(steps)

    def redo(self, steps: int = 1) -> None:
        self._session.redo(steps)

    def close(self) -> None:
        self._session.close()

    def info(self) -> dict:
        return self._do("ShowInfo")

    def history(self, as_python: bool = False, **choice: Any) -> Any:
        """One entry for each action. Or a script that does them all again, or with compare=True what changed
        between the actions `first` and `last`."""
        answer = self._do("ShowHistory", as_python=as_python, **choice)
        return next(iter(answer.values()))

    def save(self) -> None:
        """Marks this state for revert. The files are written after each change already, unless you turned that off."""
        self._do("SaveProject")

    def revert(self) -> None:
        self._do("RevertProject")

    def trust(self, trusted: bool = True) -> None:
        self._do("TrustProject", trusted=trusted)

    def comment(self, text: str) -> None:
        self._do("AddComment", text=text)

    def import_file(self, path: str | Path | list, units: str | None = None, **settings: Any) -> list[Item]:
        """arm.import_file("femur.stl", units="mm", kind="bone")"""
        return [self[id] for id in self._do("ImportFile", path=path, units=units, **settings)["items"]]

    def export_file(self, item: Item | str, path: str | Path, **settings: Any) -> dict:
        return (item if isinstance(item, Item) else self[item]).export(path, **settings)

    def add_study(self, name: str, part: Item | str, mesh: Item | str | None = None, kind: str | None = None) -> Study:
        """Writes a study with example values, which can be run at once."""
        def id_of(item: Item | str | None) -> str | None:
            return item.id if isinstance(item, Item) else item

        return self[self._do("NewStudy", name=name, part=id_of(part), mesh=id_of(mesh), kind=kind)["item"]]

    def add_camera(self, name: str, view: str | None = None) -> Camera:
        """A camera with light, which can take a picture at once: arm.add_camera("front").render()."""
        return self[self._do("NewCamera", name=name, view=view)["item"]]

    def _camera(self, camera: Camera | str | None) -> Camera:
        """The only one if none is named."""
        if isinstance(camera, Camera):
            return camera
        if camera is not None:
            return self.cameras[camera]
        if len(self.cameras) != 1:
            raise MatrixError("E-INPUT", f"The project has {len(self.cameras)} cameras", "Say which one")
        return next(iter(self.cameras))

    def take(self, path: str | Path, items: list[str], **choice: Any) -> dict:
        """Brings items with their materials and parameters from another project."""
        return self._do("TakeItems", project=path, items=items, **choice)

    def find_files(self, folder: str | Path | None = None) -> dict:
        """Searches a folder for missing files. Without one, it only lists them."""
        return self._do("FindMissingFiles", folder=folder)


def current() -> Project | None:
    """The project of the window, also before one is open there, or the one that was opened last."""
    session = current_session()
    return Project(session) if session.is_open or _core.shared_session() else None


def _opened(command: str, **inputs: Any) -> Project:
    project = Project(_core.Session("python"))
    project._do(command, **inputs)
    keep_session(project._session)
    return project


def open(path: str | Path, autosave: str | None = None) -> Project:
    """mx.open("arm.matrix"). One that is open here already is not opened again."""
    present = current()
    if present and present.is_open and autosave is None and present.folder in (Path(path).resolve(), Path(f"{path}.matrix").resolve()):
        return present
    return _opened("OpenProject", path=path, autosave=autosave)


def new(path: str | Path, name: str | None = None, start_from: str | Path | None = None) -> Project:
    """Makes a folder for a new project: mx.new("arm")."""
    return _opened("NewProject", path=path, name=name, start_from=start_from)


def Material(name: str, **values: Any) -> str:
    """Changes values of a material of the current project, or makes a new one. Gives its name, so that this
    works: femur.material = mx.Material("my bone", density="1900 kg/m^3")."""
    Commands()._do("EditMaterial", material=name, values=values)
    return name
