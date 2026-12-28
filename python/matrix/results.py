"""Runs and their results: open_run("runs/first").field("stress"). All values are in SI units."""

import json
from functools import cached_property
from pathlib import Path
from typing import Any

import numpy as np
import yaml

from matrix import _core
from matrix.commands import Commands, Say, finished
from matrix.errors import MatrixError


class Fields:
    """The fields of one part as attributes: run["biceps"].stress, or .von_Mises_stress."""

    def __init__(self, run: "Run"):
        self._run = run

    def __getattr__(self, name: str) -> np.ndarray:
        if name.startswith("_"):
            raise AttributeError(name)
        return self._run.field(name.replace("_", " "))


class Run(Commands):
    """One run. Places are those of the shape before it moved. Points and elements count from 0."""

    def __init__(self, folder: str | Path, session: Any = None):
        super().__init__(session)
        self._folder = Path(folder).absolute()

    def __repr__(self) -> str:
        return f"<run {self.id}: {', '.join(self.units)}>"

    @cached_property
    def _file(self) -> _core.RunFile:
        """Opened when it is needed, because a run that is not finished has none."""
        return _core.RunFile.open(self._folder)

    @property
    def folder(self) -> Path:
        return self._folder

    @property
    def id(self) -> str:
        return self._file.id

    @property
    def _name(self) -> str | Path:
        """What commands know it by."""
        return self._folder

    def __getitem__(self, part: str) -> Fields:
        """The values of one part: run["biceps"].stress.max()."""
        has = yaml.safe_load((self._folder / "settings.yaml").read_text("utf-8"))["part"]
        if part != has:
            raise MatrixError("E-NOTFOUND", f"The run has no part {part}", f"It has {has}")
        return Fields(self)

    def watch(self, say: Say | None = None) -> dict:
        """Waits for the end: run.watch(print). Leaving with Ctrl+C does not stop the run."""
        return finished(self._act("WatchRun", _say=say))

    def stop(self) -> None:
        """Ends the run and all its programs. What it wrote so far stays."""
        self._act("StopRun")

    def resume(self, say: Say | None = None, wait: bool = True) -> dict:
        """Goes on with a run that did not reach its end. Without waiting, it goes on by itself."""
        return finished(self._act("ResumeRun", wait=wait, _say=say))

    def log(self) -> str:
        """All that the run and its solver have said so far."""
        file = self._folder / "progress.jsonl"
        lines = file.read_text("utf-8").splitlines() if file.is_file() else []
        return "\n".join(json.loads(line)["text"] for line in lines)

    @property
    def units(self) -> dict[str, str]:
        """The name of each field, with its unit."""
        return self._file.units

    @property
    def points(self) -> np.ndarray:
        return self._file.places(True)

    @property
    def centres(self) -> np.ndarray:
        """The middle of each element."""
        return self._file.places(False)

    def field(self, name: str) -> np.ndarray:
        """One row for each point or element. A stress has xx yy zz xy yz xz."""
        return self._file.field(name)

    def summary(self) -> dict:
        """Each field with its smallest and largest value and their places, and the main results."""
        return self._act("ReadResult")

    def value(self, field: str, place: list[str]) -> list[float]:
        """The numbers at one place: value("stress", ["10 mm", "0 mm", "5 mm"])."""
        return self._act("ReadResult", field=field, place=place)["values"]

    def find(self, field: str, part: str | None = None, above: str | None = None, below: str | None = None,
             largest: int = 10) -> list[dict]:  # fmt: skip
        """The places with the most extreme values: find("von Mises stress", above="5 MPa")."""
        return self._act("FindValues", field=field, part=part, above=above, below=below, largest=largest)["places"]

    def picture(self, path: str | Path, view: str = "front", field: str | None = None, **settings: Any) -> Path:
        """Saves a picture. `settings` are the inputs of SavePicture, such as size="1600 x 1000" or yes=True."""
        return Path(self._act("SavePicture", target=path, view=view, field=field, **settings)["files"][0])

    def table(self, path: str | Path, field: str, yes: bool = False) -> Path:
        """Writes one field with places and units to a .csv file."""
        return Path(self._act("ReadResult", target=path, field=field, yes=yes)["files"][0])

    def export(self, path: str | Path, yes: bool = False) -> list[Path]:
        """Writes the whole result to any format of ParaView, such as .vtkhdf, .stl, or .gltf."""
        return [Path(one) for one in self._act("ReadResult", target=path, yes=yes)["files"]]

    def plot(self, field: str, **line: Any) -> dict:
        """Values along a line, from=[...] and to=[...], or without them how often each value is found."""
        return self._act("Plot", field=field, **line)

    def checks(self) -> dict:
        """Whether the result can be trusted: balance of forces, volume, numbers, and files."""
        return self._act("CheckResult")

    def compare(self, other: "Run | str | Path") -> dict:
        """What differs from another run: settings, versions, results, and fields."""
        return self._act("CompareRuns", other=other.folder if isinstance(other, Run) else other)

    def _act(self, command: str, **inputs: Any) -> dict:
        return self._do(command, run=self._name, **inputs)


def open_run(folder: str | Path) -> Run:
    """A finished run in any folder. E-RESULT or E-NOTFOUND if there is none."""
    run = Run(folder)
    run._file  # noqa: B018, so that a wrong folder is told at once
    return run
