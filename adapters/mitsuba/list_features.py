"""Lists every part that Mitsuba has, with its settings, as JSON. Runs inside Mitsuba's own Python:
python list_features.py SOURCE catalogue.json

The parts are the files in Mitsuba's own folder of plugins. Their settings stand in the notes of its source, in one
table for each part. Nothing is typed by hand.
"""

import json
import re
import sys
from pathlib import Path

import mitsuba as mi

KINDS = {
    "bsdf": "material", "emitter": "light", "sensor": "camera", "film": "film", "sampler": "sampler",
    "integrator": "integrator", "rfilter": "filter", "shape": "shape", "texture": "texture", "spectrum": "spectrum",
    "volume": "volume", "medium": "medium", "phase": "phase",
}  # fmt: skip
NOTE = re.compile(r"^\.\. _([a-z]+)-([a-z0-9_]+):\n(.*?)(?=^\.\. _[a-z]+-|\Z)", re.M | re.S)
ROW = re.compile(r"^ \* - (.*?)(?=^ \* - |^\S|\Z)", re.M | re.S)
WORD = re.compile(r"\|(\w+)\||:paramtype:`([^`]+)`|``([^`]+)``|:monosp:`([^`]+)`")
STANDARD = re.compile(r"\(Default:\s*(.*?)\)(?:\s|$|\.)", re.S)
TYPES = {"int": "whole", "float": "number", "bool": "flag", "string": "text", "spectrum": "colour", "point": "place",
         "vector": "direction"}  # fmt: skip


def plain(text: str) -> str:
    """Without the marks of the manual."""
    text = re.sub(r":[a-z:]+:`([^`<]+?)(?:\s*<[^`>]*>)?`", r"\1", text)
    text = re.sub(r"\|(\w+)\|", r"\1", text).replace("``", "").replace("`", "").replace("---", ", ").replace("*", "")
    return " ".join(text.split())


def standard_of(text: str, name: str, names: list[str]):
    found = STANDARD.search(text)
    if not found:
        return None
    words = plain(found[1])
    several = re.split(r",\s*", words)
    if len(names) > 1 and len(several) == len(names):  # "width, height" and "768, 576"
        words = several[names.index(name)]
    try:
        return json.loads(words)
    except ValueError:
        return words


def choices_of(help: str) -> list[str]:
    listed = re.search(r"[Oo]ptions are(.*?)(?:\.\s|\.$|\(Default|$)", help, re.S)
    if not listed:
        return []
    found = re.findall(r":monosp:`([^`]+)`", listed[1])
    return list(dict.fromkeys(found)) if len(found) > 1 else []


def settings_in(note: str) -> list[dict]:
    if ".. pluginparameters::" not in note:
        return []
    table = re.split(r"\n(?=[^\s])", note.split(".. pluginparameters::", 1)[1], maxsplit=1)[0]
    settings = []
    for row in ROW.finditer(table + "\n"):
        cells = re.split(r"^\s+- ", row[1], flags=re.M)
        flags = cells[3] if len(cells) > 3 else ""
        if len(cells) < 3 or "readonly" in flags:
            continue
        kinds = ["".join(one) for one in WORD.findall(cells[1])] or [plain(cells[1])]
        is_part = plain(cells[0]).lower().startswith("(nested")
        names = [kinds[0]] if is_part else [plain(one) for one in cells[0].split(",")]
        for name in names:
            one = {"name": name, "type": "part" if is_part else TYPES.get(kinds[0].lower(), kinds[0]),
                   "standard": standard_of(cells[2], name, names), "help": plain(cells[2])}  # fmt: skip
            if len(kinds) > 1:
                one["also"] = kinds[1:]
            if choices := choices_of(cells[2]):
                one["choices"] = choices
            settings.append(one)
    return settings


def title_of(note: str) -> str:
    return plain(re.sub(r"\(:monosp:.*", "", note.strip().splitlines()[0]))


def parts(source: Path) -> dict[tuple[str, str], dict]:
    found = {}
    for file in sorted([*source.glob("src/**/*.cpp"), *source.glob("src/python/**/*.py")]):
        for kind, name, note in NOTE.findall(file.read_text("utf-8")):
            if kind in KINDS:
                name = re.search(r":monosp:`([\w]+)`", note.strip().splitlines()[0] + ":monosp:`" + name + "`")[1]
                found[KINDS[kind], name] = {"name": name, "kind": KINDS[kind], "group": file.parent.name,
                                            "help": title_of(note), "settings": settings_in(note)}  # fmt: skip
    return found


def plugins() -> list[str]:
    return sorted(one.stem for one in (Path(mi.__file__).parent / "plugins").glob("*.so"))


def functions() -> list[dict]:
    variant = {"name": "variant", "type": "text", "standard": "llvm_ad_rgb", "choices": list(mi.variants()),
               "help": "How it calculates: scalar is slow and needs nothing, llvm uses the processor, cuda an NVIDIA card"}
    return [
        {"name": "render", "kind": "function", "group": "mitsuba", "help": "Makes a picture from a scene file of Mitsuba",
         "settings": [variant, {"name": "spp", "type": "whole", "standard": None, "help": "Rays for each point"},
                      {"name": "seed", "type": "whole", "standard": 0, "help": "The same number gives the same noise"},
                      {"name": "threads", "type": "whole", "standard": 2, "help": "At least 2, or it hangs"}]},
        {"name": "OptixDenoiser", "kind": "function", "group": "mitsuba",
         "help": "Takes noise out of a picture, for people only. Needs an NVIDIA graphics card", "settings": []},
        {"name": "convert", "kind": "function", "group": "mitsuba", "help": "Writes a picture in another format",
         "settings": []},
    ]  # fmt: skip


def main(source: Path, target: Path) -> None:
    known = parts(source)
    named = {name for _, name in known}
    for name in plugins():
        if name not in named:  # used by other parts only, so its writers do not describe it
            known["helper", name] = {"name": name, "kind": "helper", "group": "helpers",
                                     "help": "Used by other parts. Mitsuba does not describe it", "settings": []}  # fmt: skip
    catalogue = {"version": mi.__version__, "features": [*functions(), *known.values()]}
    target.write_text(json.dumps(catalogue), "utf-8")


if __name__ == "__main__":
    main(Path(sys.argv[1]), Path(sys.argv[2]))
