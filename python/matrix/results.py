"""Finished runs: open_run("runs/first").field("stress"). All values are in SI units."""

from pathlib import Path
from typing import Any

import numpy as np

from matrix import _core
from matrix.tools import Commands


class Run(Commands):
    """One finished run. Places are those of the shape before it moved. Points and elements count from 0."""

    def __init__(self, folder: str | Path, session: Any = None):
        super().__init__(session)
        self._file = _core.RunFile.open(folder)
        self.folder = Path(folder).absolute()
        self.id = self._file.id

    def __repr__(self) -> str:
        return f"<run {self.id}: {', '.join(self.units)}>"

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
        return self._do(command, run=self.folder, **inputs)


def open_run(folder: str | Path) -> Run:
    return Run(folder)
