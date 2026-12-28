"""Which words of the command line stand for which command of the core.

Options, help, and checks come from the core. Here is only what it cannot know: the words, their order, and which
command is meant where one word stands for several.
"""

from collections.abc import Callable
from dataclasses import dataclass, field

from matrix.cli.send import inputs_of
from matrix.errors import MatrixError

Chosen = tuple[str, dict]  # a command of the core, and its inputs


@dataclass(frozen=True)
class Verb:
    commands: tuple[str, ...]  # of the core. The first one, unless `choose` takes another
    words: tuple[str, ...] = ()  # inputs without an option name, in their order. "..." stands for several
    only: tuple[str, ...] | None = None  # options. All other inputs if left out
    names: dict[str, tuple[str, ...]] = field(default_factory=dict)  # options that are not called like the input
    extra: dict[str, tuple[str, str]] = field(default_factory=dict)  # words and options of our own: kind and help
    choose: Callable[[dict], Chosen] | None = None
    free_options: str = ""  # the input that takes all options that nobody knows
    asks: bool = False  # it can delete or replace something, and the core has no input "yes" for it


OUTPUT = {"target": ("--output", "-o")}


def verb(command: str, *words: str, **more) -> Verb:
    return Verb((command,), words, **more)


def split(change: str) -> tuple[str, str]:
    name, equals, value = change.partition("=")
    if not name or not equals:
        raise MatrixError("E-INPUT", f"{change} is not a change", "Write it as NAME=VALUE, with quotes around spaces")
    return name.strip(), value.strip()


def only_one(files: list[str] | None) -> str:
    if not files or len(files) != 1:
        raise MatrixError("E-INPUT", "This works on one file at a time", "Give one file")
    return files[0]


def choose_repair(given: dict) -> Chosen:
    if "target" not in given:
        return "RepairGeometry", given
    return "RepairFile", given | {"source": only_one(given.pop("parts", None))}


def choose_import(given: dict) -> Chosen:
    if "part" not in given:
        return "ImportFile", given
    return "ImportMesh", given | {"path": only_one(given["path"])}


def choose_results(given: dict) -> Chosen:
    if given.pop("checks", False):
        return "CheckResult", given
    if "find" in given:
        return "FindValues", {"field": given.pop("find")} | given
    if "picture" in given:
        return "SavePicture", {"target": given.pop("picture")} | given
    return "ReadResult", given


def choose_set(given: dict) -> Chosen:
    if "change" not in given:
        return "SetParameter", given
    name, value = split(given.pop("change"))
    start, _, rest = name.partition(".")
    if start == "project" and rest in inputs_of("SetProjectSettings"):
        return "SetProjectSettings", given | {rest: value}
    if start == "project" and rest.startswith("settings."):
        return "SetProjectSettings", given | {"settings": {rest.removeprefix("settings."): value}}
    if "." in name or "[" in name:
        return "SetValue", given | {"item": name, "value": value}
    return "SetParameter", given | {"name": name, "value": value}


def choose_render(given: dict) -> Chosen:
    if given.pop("film", False):
        return "RenderAnimation", given
    return "RenderImage", given


def choose_comment(given: dict) -> Chosen:
    if given["item"] == "project":
        del given["item"]
    return "AddComment", given


def choose_setting(given: dict) -> Chosen:
    name, value = split(given["change"])
    return "UserSettings", {"name": name, "value": value}


def choose_option(given: dict) -> Chosen:
    name, equals, value = given.pop("change").partition("=")
    return "SetSolverOption", given | {"name": name} | ({"value": value} if equals else {})


def choose_material(given: dict) -> Chosen:
    return "EditMaterial", given | {"values": dict(map(split, given["values"]))}


def choose_feature(given: dict) -> Chosen:
    return "AddPhysics", given | ({"values": dict(map(split, given["values"]))} if "values" in given else {})


CHANGE = {"change": ("NAME=VALUE", "What to change")}

# A name of two words is a command in a group.
VERBS: dict[str, Verb] = {
    "new": verb("NewProject", "path"),
    "info": verb("ShowInfo"),
    "trust": verb("TrustProject", "path"),
    "set": Verb(("SetParameter", "SetProjectSettings", "SetValue"), ("change",), only=("meaning", "table"), choose=choose_set,
                extra={"change": ("NAME=VALUE", "hand_load=20N for a parameter, project.author=NAME for the project, or "
                                                "ITEM.NAME=VALUE for any value of an item")}),
    "history": verb("ShowHistory"),
    "undo": verb("Undo", "steps"),
    "redo": verb("Redo", "steps"),
    "revert": verb("RevertProject"),
    "rename": verb("RenameItem", "item", "name"),
    "duplicate": verb("DuplicateItem", "item", "name"),
    "delete": verb("DeleteItem", "item", asks=True),
    "suppress": verb("SuppressItem", "item"),
    "tag": verb("TagItem", "item", "tags..."),
    "comment": verb("AddComment", "item", "text", choose=choose_comment),
    "take": verb("TakeItems", "project", "items..."),
    "find-files": verb("FindMissingFiles", "folder"),
    "import": Verb(("ImportFile", "ImportMesh"), ("path...",), choose=choose_import),
    "refresh": verb("RefreshFile", "item"),
    "convert": verb("ConvertFile", "source", "target", asks=True),
    "export": verb("ExportItem", "item", "target", asks=True),
    "view": verb("ViewFile", "file"),
    "repair": Verb(("RepairGeometry", "RepairFile"), ("parts...",), choose=choose_repair, names=OUTPUT, asks=True,
                   only=("target", "units", "join", "largest_hole", "smallest_piece", "max_change")),
    "fibres": verb("MakeFibres", "muscle"),
    "material set": verb("SetMaterial", "region", "material"),
    "material edit": verb("EditMaterial", "material", "values...", choose=choose_material),
    "study new": verb("NewStudy", "name"),
    "camera new": verb("NewCamera", "name"),
    "camera light": verb("AddLight", "kind"),
    "camera check": verb("CheckCamera", "run"),
    "camera looks": verb("ListLooks"),
    "render": Verb(("RenderImage", "RenderAnimation"), ("run",), choose=choose_render,
                   extra={"film": ("flag", "Makes pictures over the time of a run, or along the path of the camera")}),
    "study part": verb("AddPart", "study", "part"),
    "study condition": verb("AddCondition", "study", "kind", "region"),
    "study contact": verb("AddContact", "study", "a", "b"),
    "study feature": verb("AddPhysics", "study", "feature", "values...", choose=choose_feature),
    "study step": verb("AddStep", "study", "name"),
    "study curve": verb("SetCurve", "study", "name", "points"),
    "study outputs": verb("ChooseOutputs", "study"),
    "region add": verb("NameRegion", "part", "name", "faces"),
    "region show": verb("MeasureRegion", "region"),
    "status": verb("ListRuns"),
    "watch": verb("WatchRun", "run"),
    "stop": verb("StopRun", "run"),
    "continue": verb("ResumeRun", "run"),
    "results": Verb(("ReadResult", "FindValues", "CheckResult", "SavePicture"), ("run",), choose=choose_results, names=OUTPUT,
                    extra={"find": ("FIELD", "Finds the places with its largest values, or those beyond a limit"),
                           "checks": ("flag", "Checks the balance of forces, the volume, the numbers, and the files"),
                           "picture": ("FILE", "Draws the run, and saves the picture")}),
    "plot": verb("Plot", "run", names=OUTPUT | {"field": ("--value",)}),
    "compare": verb("CompareRuns", "run", "other"),
    "tool list": verb("ListTools"),
    "tool describe": verb("DescribeTool", "tool", "feature"),
    "tool search": verb("SearchTools", "words..."),
    "tool get": verb("GetOption", "tool", "name"),
    "tool set": verb("SetSolverOption", "tool", "change", only=(), choose=choose_option,
                     extra={"change": ("NAME=VALUE", "Such as solver/solid.dtol=1e-6. A name alone brings the standard value back")}),
    "tool call": verb("CallTool", "tool", "function", names=OUTPUT, free_options="values"),
    "tool open": verb("OpenTool", "tool", "file"),
    "tool link": verb("LinkTool", "tool", "path"),
    "exec": verb("RunTool", "tool", "arguments..."),
    "unit": verb("ConvertUnit", "value", "unit"),
    "settings list": verb("UserSettings", only=("search", "changed")),
    "settings get": verb("UserSettings", "name", only=()),
    "settings set": verb("UserSettings", "change", only=(), extra=CHANGE, choose=choose_setting),
    "settings reset": verb("UserSettings", "name", only=(), asks=True, choose=lambda given: ("UserSettings", given | {"reset": True})),
    "settings export": verb("UserSettings", "export", only=(), asks=True),
    "settings import": verb("UserSettings", "import", only=()),
}  # fmt: skip

# Written out in main.py, because they also work on single files or start other programs.
OWN = {"open": ("OpenProject",), "check": ("CheckFile", "CheckStudy"), "mesh": ("MeshFile", "GenerateMesh", "MeshAgain"), "run": ("RunStudy",),
       "doctor": ("CheckComputer",)}  # fmt: skip
