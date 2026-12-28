"""Reads a study file, and names every mistake by its line and field. All values become SI."""

import difflib
import itertools
import math
import os
from dataclasses import dataclass, field
from pathlib import Path

import yaml

from matrix import _core
from matrix.errors import MatrixError, Problem
from matrix.manager import registry

NEO_HOOKEAN = "neo-Hookean"
ACTIVE = "active fiber stress"
MOST = 1_000_000  # steps or cores. More is a slip of the pen
LOCKING = 0.45  # above this Poisson's ratio our four-corner elements are clearly too stiff


@dataclass
class Value:
    """A number of a material, and where it comes from."""

    si: float
    text: str
    source: str
    uncertainty: str = ""


@dataclass
class Condition:
    kind: str
    where: str
    value: tuple[float, float, float] = (0.0, 0.0, 0.0)  # m for a move, N for a load


@dataclass
class Study:
    name: str = ""
    description: str = ""
    part: str = ""
    shape: Path = Path()
    units: str = ""
    credit: str = ""
    mesher: str = "ftetwild"
    size_m: float = 0.0  # 0: chosen from the shape
    max_change_m: float = 0.0
    mesh_file: Path | None = None  # a finished mesh, in place of a size
    regions: dict[str, tuple[float, float]] = field(default_factory=dict)  # shares of the length
    material: str = ""
    models: list[str] = field(default_factory=list)
    values: dict[str, Value] = field(default_factory=dict)
    valid_strain: tuple[float, float] | None = None  # what the values of the material stand for
    fibres: tuple[str, str] | None = None  # from this region to that
    step: str = ""
    solver: str = ""
    conditions: list[Condition] = field(default_factory=list)
    activation: float = 0.0
    steps: int = 10
    cores: int = 1
    time_s: float = 3600.0


@dataclass
class Reading:
    study: Study
    problems: list[Problem]
    defaults: list[str]  # fields that the file leaves out

    @property
    def mistakes(self) -> list[Problem]:
        return [p for p in self.problems if p.level == "stop"]


KINDS = {yaml.ScalarNode: "one value", yaml.SequenceNode: "a list", yaml.MappingNode: "a block of fields"}


class Block:
    """The fields of one block. It remembers what was asked for, so that unknown names can be refused."""

    def __init__(self, reading: Reading, node: yaml.Node, name: str):
        self.reading, self.node, self.name = reading, node, name
        self.fields: dict[str, yaml.Node] = {}
        self.places: dict[str, yaml.Node] = {}
        self.asked: list[str] = []
        for key, value in node.value:
            if not isinstance(key, yaml.ScalarNode):
                self.problem(key, "", "The name of a field is not plain text", "Write it as in examples/")
                continue
            text = key.value
            if text in self.fields:
                self.problem(key, text, "This field is there twice", "Remove one of them")
            self.fields[text], self.places[text] = value, key

    def path(self, name: str) -> str:
        return f"{self.name}.{name}" if self.name else name

    def problem(self, node, name, text, fix, code="E-CONFIG", level="stop"):
        line = node.start_mark.line + 1
        self.reading.problems.append(Problem(code, text, fix, line, self.path(name) if name else self.name, level))

    def get(self, name: str, kind: type = yaml.ScalarNode, required: bool = True) -> yaml.Node | None:
        self.asked.append(name)
        node = self.fields.get(name)
        if node is None:
            if required:
                self.problem(self.node, name, "This field is missing", "Add it")
            else:
                self.reading.defaults.append(self.path(name))
        elif node.tag == "tag:yaml.org,2002:null" or (kind is yaml.ScalarNode and node.value == ""):
            self.problem(node, name, "This field is empty", "Give a value, or remove it")
        elif not isinstance(node, kind):
            self.problem(node, name, f"This is {KINDS[type(node)]}, not {KINDS[kind]}", "Write it as in examples/")
        else:
            return node
        return None

    def text(self, name: str, required: bool = True, choices=(), default: str = "") -> str:
        node = self.get(name, required=required)
        if node is None:
            return default
        if choices and node.value not in choices:
            self.problem(node, name, f'"{node.value}" is not known here', f"Use {' or '.join(choices)}")
            return default
        return node.value

    def quantity(self, name: str, kind: str, required=True, default=0.0, low=-math.inf, high=math.inf, open_ends=True):
        node = self.get(name, required=required)
        return default if node is None else self.number(node, name, kind, default, low, high, open_ends)

    def number(self, node, name, kind, default=0.0, low=-math.inf, high=math.inf, open_ends=True) -> float:
        if not isinstance(node, yaml.ScalarNode):
            self.problem(node, name, f"This is {KINDS[type(node)]}, not one value", "Write it as in examples/")
            return default
        try:
            value = _core.parse_quantity(node.value, kind)
        except MatrixError as error:
            self.problem(node, name, error.text, error.fix, error.code)
            return default
        inside = low < value < high if open_ends else low <= value <= high
        if not inside or not math.isfinite(value):
            limits = f"above {low:g}" if high == math.inf else f"from {low:g} to {high:g}"
            self.problem(node, name, f"{node.value} is not possible here", f"Give a value {limits}, in SI units")
            return default
        return value

    def whole(self, name: str, default: int) -> int:
        node = self.get(name, required=False)
        if node is None:
            return default
        text = node.value
        if not (text.isascii() and text.isdigit() and len(text) <= len(str(MOST)) and 1 <= int(text) <= MOST):
            shown = text if len(text) < 40 else text[:40] + "..."
            self.problem(node, name, f'"{shown}" is not a whole number from 1 to {MOST}', "Write a number such as 4")
            return default
        return int(text)

    def block(self, name: str, required: bool = True) -> "Block | None":
        node = self.get(name, yaml.MappingNode, required)
        return Block(self.reading, node, self.path(name)) if node is not None else None

    def items(self, name: str) -> list["Block"]:
        """A list of blocks."""
        node = self.get(name, yaml.SequenceNode)
        blocks = []
        for i, item in enumerate(node.value if node is not None else []):
            where = f"{name}[{i + 1}]"
            if isinstance(item, yaml.MappingNode):
                blocks.append(Block(self.reading, item, self.path(where)))
            else:
                self.problem(item, where, f"This is {KINDS[type(item)]}, not a block of fields", "Write it as in examples/")
        return blocks

    def row(self, name: str, count: int, kind: str) -> tuple[float, ...] | None:
        """A fixed number of values, such as the three parts of a force."""
        node = self.get(name, yaml.SequenceNode)
        if node is None:
            return None
        if len(node.value) != count:
            self.problem(node, name, f"This has {len(node.value)} values, not {count}", "Write it as in examples/")
            return None
        return tuple(self.number(value, name, kind) for value in node.value)

    def link(self, name: str) -> str:
        """The name of a region. It must exist."""
        node = self.get(name)
        if node is None:
            return ""
        known = self.reading.study.regions
        if node.value not in known:
            listed = ", ".join(known) or "none"
            self.problem(node, name, f'There is no region "{node.value}"', f"Known regions: {listed}", "E-NOTFOUND")
        return node.value

    def finish(self):
        """Refuses names that nobody asked for."""
        for name in self.fields.keys() - set(self.asked):
            near = difflib.get_close_matches(name, self.asked, 1)
            fix = f'Did you mean "{near[0]}"?' if near else f"Known here: {', '.join(self.asked)}"
            self.problem(self.places[name], name, "This name is not known here", fix)


def read_study(file: str | Path) -> Reading:
    """Raises MatrixError only when the file cannot be read as YAML at all."""
    file = Path(file)
    try:
        root = yaml.compose(file.read_text("utf-8"), Loader=yaml.SafeLoader)
    except (OSError, UnicodeDecodeError) as error:
        raise MatrixError("E-READ", f"{file} cannot be read: {error}", "Check its name and place") from None
    except yaml.YAMLError as error:
        mark = getattr(error, "problem_mark", None)
        line = mark.line + 1 if mark else None
        what = getattr(error, "problem", None) or str(error)
        problem = Problem("E-CONFIG", f"This is not correct YAML: {what}", "Correct it", line, "the file")
        return Reading(Study(), [problem], [])
    except RecursionError:
        problem = Problem("E-CONFIG", "Blocks lie in each other hundreds of times", "Start from examples/", 1, "the file")
        return Reading(Study(), [problem], [])
    if not isinstance(root, yaml.MappingNode):
        return Reading(Study(), [Problem("E-CONFIG", "This holds no fields", "Start from examples/", 1, "the file")], [])

    reading = Reading(Study(), [], [])
    study = reading.study
    top = Block(reading, root, "")
    number = top.text("format")
    if number and number != "1":
        top.problem(top.fields["format"], "format", f'Format "{number}" is not known', "Use 1, or a newer version of The Matrix", "E-VERSION")
    study.name = top.text("study")
    if study.name and not all(c.isalnum() or c in "-_" for c in study.name):
        top.problem(top.fields["study"], "study", "This name is also used for a folder", "Use letters, digits, - and _")
    study.description = top.text("description", required=False)
    read_part(top, study, file.absolute().parent)
    read_mesh(top, study, file.absolute().parent)
    read_regions(top, study)
    read_material(top, study)
    read_fibres(top, study)
    read_step(top, study)
    if limits := top.block("resources", required=False):
        study.cores = limits.whole("cores", study.cores)
        if study.cores > (here := os.process_cpu_count() or 1):
            limits.problem(limits.places["cores"], "cores", f"This computer has only {here}", "They are all used", level="warn")
            study.cores = here
        study.time_s = limits.quantity("time", "time", required=False, default=study.time_s, low=0)
        limits.finish()
    top.finish()
    reading.problems.sort(key=lambda p: p.line or 0)
    return reading


def path_of(block: Block, name: str, folder: Path, required: bool = True) -> Path | None:
    """A file, from the folder of the study, or from $MATRIX_ANATOMY. It must exist."""
    text = block.text(name, required)
    if not text:
        return None
    start = "$MATRIX_ANATOMY/"
    fix = "Paths start at the folder of the study"
    if text.startswith(start):
        inside = text.removeprefix(start)
        path = registry.anatomy_folder() / inside
        if (known := registry.SHAPES.get(inside.split("/")[0])) is not None:
            fix = f"Run: {known[1]}"
    else:
        path = folder / text
    try:
        path = folder / path.expanduser() if text.startswith("~") else path
        there = path.is_file()
    except (OSError, RuntimeError, ValueError):  # a name that is too long, or an unknown user
        there = False
    if not there:
        shown = str(path) if len(str(path)) < 300 else str(path)[:300] + "..."
        block.problem(block.fields[name], name, f"There is no file {shown}", fix, "E-NOTFOUND")
        return None
    return path


def read_part(top: Block, study: Study, folder: Path):
    if part := top.block("part"):
        study.part = part.text("name")
        study.shape = path_of(part, "file", folder) or Path()
        study.units = part.text("units", choices=("mm", "cm", "m", "in", "inch"))
        study.credit = part.text("credit", required=False)
        part.finish()


def read_mesh(top: Block, study: Study, folder: Path):
    mesh = top.block("mesh", required=False)
    if mesh is None:
        return
    study.mesh_file = path_of(mesh, "file", folder, required=False)
    study.mesher = mesh.text("mesher", required=False, choices=("ftetwild",), default="ftetwild")
    study.size_m = mesh.quantity("size", "length", required=False, low=0)
    study.max_change_m = mesh.quantity("max_change", "length", required=False, low=0)
    if study.mesh_file and ("size" in mesh.fields or "max_change" in mesh.fields):
        mesh.problem(mesh.places["file"], "file", "A finished mesh has a size already", "Give a file or a size, not both")
    mesh.finish()


def read_regions(top: Block, study: Study):
    regions = top.block("regions")
    if regions is None:
        return
    for name in regions.fields:
        if (region := regions.block(name)) is None:
            continue
        shares = region.row("along", 2, "number")
        region.finish()
        study.regions[name] = shares or (0.0, 1.0)
        if shares and not 0 <= shares[0] < shares[1] <= 1:
            region.problem(region.fields["along"], "along", "This is not a piece of the length",
                           "Give two shares, such as [0, 0.1] for the lowest tenth")  # fmt: skip


def read_value(block: Block, name: str, kind: str, study: Study, required=True, default=0.0, **limits):
    """A value of a material. Without its source it is refused."""
    if (entry := block.block(name, required)) is None:
        study.values[name] = Value(default, f"{default:g}", "default of the program")
        return
    si = entry.quantity("value", kind, default=default, **limits)
    node = entry.fields.get("value")
    text = node.value if isinstance(node, yaml.ScalarNode) else ""
    study.values[name] = Value(si, text, entry.text("source"), entry.text("uncertainty", required=False))
    entry.finish()


def read_material(top: Block, study: Study):
    if (material := top.block("material")) is None:
        return
    study.material = material.text("name")
    read_value(material, "density", "density", study, low=0)
    if mechanical := material.block("mechanical"):
        node = mechanical.fields.get("model")
        if isinstance(node, yaml.SequenceNode):
            mechanical.asked.append("model")
            study.models = [item.value if isinstance(item, yaml.ScalarNode) else "" for item in node.value]
        elif text := mechanical.text("model"):
            study.models = [text]
        if node is not None and study.models not in ([], [NEO_HOOKEAN], [NEO_HOOKEAN, ACTIVE]):
            mechanical.problem(node, "model", "This material is not known yet",
                               f"Use {NEO_HOOKEAN}, or [{NEO_HOOKEAN}, {ACTIVE}] for a muscle")  # fmt: skip
        if values := mechanical.block("parameters"):
            read_value(values, "youngs_modulus", "pressure", study, low=0)
            read_value(values, "poisson_ratio", "number", study, low=-1, high=0.5)
            if ACTIVE in study.models:
                read_value(values, "active_stress", "pressure", study, low=0)
                # Thelen 2003, as in OpenSim's Thelen2003Muscle
                read_value(values, "force_length_width", "number", study, required=False, default=0.45, low=0)
            values.finish()
            if (ratio := study.values.get("poisson_ratio")) and ratio.si > LOCKING:
                values.problem(values.places["poisson_ratio"], "poisson_ratio",
                               f"Above {LOCKING}, our elements are much too stiff, by 9 to 36 % in our own trials",
                               "Use a lower value, or do not trust the forces", level="warn")  # fmt: skip
        mechanical.finish()
    if limits := material.block("valid_for", required=False):
        study.valid_strain = limits.row("strain", 2, "number")
        if study.valid_strain and not -1 <= study.valid_strain[0] <= 0 <= study.valid_strain[1]:
            limits.problem(limits.fields["strain"], "strain", "This is not a range with the part at rest in it",
                           "Give shares of the length, such as [-0.3, 0.6]")  # fmt: skip
        limits.finish()
    material.finish()


def read_fibres(top: Block, study: Study):
    active = ACTIVE in study.models
    if fibres := top.block("fibres", required=active):
        study.fibres = (fibres.link("start"), fibres.link("end"))
        if study.fibres[0] and study.fibres[0] == study.fibres[1]:
            fibres.problem(fibres.fields["end"], "end", "Fibres start and end in the same region", "Name two regions")
        fibres.finish()


def read_step(top: Block, study: Study):
    steps = top.items("steps")
    if len(steps) != 1:
        if "steps" in top.fields:
            top.problem(top.places["steps"], "steps", f"There are {len(steps)} steps", "Only one can be run so far")
        return
    step = steps[0]
    study.step = step.text("id")
    study.solver = step.text("solver", choices=("febio",))
    physics = step.get("physics", yaml.SequenceNode, required=False)
    names = [isinstance(item, yaml.ScalarNode) and item.value for item in physics.value] if physics is not None else []
    if physics is not None and names != ["structure"]:
        step.problem(physics, "physics", "Only [structure] can be solved so far", "Write physics: [structure]")
    if settings := step.block("settings", required=False):
        study.steps = settings.whole("steps", study.steps)
        settings.finish()

    kinds = ("hold", "move", "load", "activation")
    all_known, activations = True, 0
    for one in step.items("conditions"):
        kind = one.text("kind", choices=kinds)
        all_known = all_known and kind != ""
        if kind == "activation":
            study.activation = one.quantity("value", "number", low=0, high=1, open_ends=False)
            activations += 1
            if activations == 2:
                one.problem(one.node, "kind", "There are two activations", "Remove one")
            if ACTIVE not in study.models:
                one.problem(one.node, "kind", f"The material has no {ACTIVE}", "Remove it, or change the model")
        elif kind:
            where = one.link("where")
            value = (0.0, 0.0, 0.0)
            if kind != "hold":
                value = one.row("value", 3, "length" if kind == "move" else "force") or value
            study.conditions.append(Condition(kind, where, value))
        if kind:
            one.finish()
    if "conditions" in step.fields and all_known and all(c.kind == "load" for c in study.conditions):
        step.problem(step.places["conditions"], "conditions", "Nothing holds the part", "Add a hold")
    if "conditions" in step.fields and all_known:
        if ACTIVE in study.models and not activations:
            step.problem(step.places["conditions"], "conditions", "Nothing makes the muscle active, so it rests",
                         "Add an activation, such as {kind: activation, value: 1}", level="warn")  # fmt: skip
        elif study.activation == 0 and not any(any(c.value) for c in study.conditions):
            step.problem(step.places["conditions"], "conditions", "Nothing acts on the part, so nothing will happen",
                         "Add a load, a move, or an activation", level="warn")  # fmt: skip
    placed = [c.where for c in study.conditions if c.kind != "load" and c.where in study.regions]
    for a, b in itertools.combinations(placed, 2):
        if max(study.regions[a][0], study.regions[b][0]) <= min(study.regions[a][1], study.regions[b][1]):
            step.problem(step.places["conditions"], "conditions", f'"{a}" and "{b}" share points, and both are held or moved',
                         "Choose regions that do not touch")  # fmt: skip
    step.finish()
