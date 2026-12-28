"""Every function and setting of the outside tools: mx.tools["NAME"].describe("FEATURE")."""

import warnings
from collections.abc import Iterator, MutableMapping
from functools import cache
from pathlib import Path
from typing import Any

from matrix import _core


@cache
def _own_session() -> Any:
    return _core.Session("python")


class Commands:
    """Sends commands to a session: the given one, or that of the window, or else one without a project."""

    def __init__(self, session: Any = None):
        self._session = session

    def _do(self, command: str, **inputs: Any) -> dict:
        session = self._session or _core.shared_session() or _own_session()
        value, notes = session.execute(command, {name: one for name, one in inputs.items() if one is not None})
        for note in notes:
            warnings.warn(f"{note.text}. {note.fix}", stacklevel=3)
        return value


class Options(MutableMapping):
    """Settings of one tool that the project changed: options["solver/solid.dtol"] = 1e-6. Every setting of the
    tool can be read. Deleting one brings its standard value back."""

    def __init__(self, tool: "Tool"):
        self._tool = tool

    def __getitem__(self, name: str) -> Any:
        return self.describe(name)["value"]

    def __setitem__(self, name: str, value: Any) -> None:
        text = ", ".join(map(str, value)) if isinstance(value, (list, tuple)) else str(value)
        self._tool._do("SetSolverOption", tool=self._tool.name, name=name, value=text)

    def __delitem__(self, name: str) -> None:
        self._tool._do("SetSolverOption", tool=self._tool.name, name=name)

    def __iter__(self) -> Iterator[str]:
        return iter(self._tool._do("GetOption", tool=self._tool.name)["options"])

    def __len__(self) -> int:
        return len(list(iter(self)))

    def describe(self, name: str) -> dict:
        """Its value, standard value, unit, limits, and choices."""
        return self._tool._do("GetOption", tool=self._tool.name, name=name)


class Tool(Commands):
    """One tool. Functions and settings have the tool's own names."""

    def __init__(self, name: str, session: Any = None):
        super().__init__(session)
        self.name = name
        self.options = Options(self)

    def __repr__(self) -> str:
        return f"<tool {self.name}>"

    def describe(self, feature: str | None = None, **search: Any) -> dict:
        """All settings of one feature, or a list of features: describe(kind="material", count=20)."""
        return self._do("DescribeTool", tool=self.name, feature=feature, **search)

    def search(self, words: str, **search: Any) -> list[dict]:
        return self._do("SearchTools", tool=self.name, words=words, **search)["features"]

    def call(self, function: str, source: str | Path | None = None, target: str | Path | None = None, yes: bool = False,
             **values: Any) -> dict:  # fmt: skip
        """Runs one function on a file: call("Contour", "result.vtu", "level.vtp", Isosurfaces=[1e6]).

        `yes` lets it run code and replace files.
        """
        return self._do("CallTool", tool=self.name, function=function, source=source, target=target, yes=yes, values=values)

    def run(self, *arguments: Any, folder: str | Path | None = None) -> dict:
        """Runs the program with its own arguments, and waits."""
        return self._do("RunTool", tool=self.name, arguments=[str(one) for one in arguments], folder=folder)

    def open(self, file: str | Path | None = None) -> dict:
        """Opens the tool's own window on a copy of the file."""
        return self._do("OpenTool", tool=self.name, file=file)


class Tools(Commands):
    """All tools: tools.NAME, or tools["NAME"] where the name has other signs."""

    def search(self, words: str, **search: Any) -> list[dict]:
        """Finds features in all tools by words."""
        return self._do("SearchTools", words=words, **search)["features"]

    def link(self, name: str, path: str | Path | None) -> dict:
        """Uses your own copy of a tool, or adds one with a folder that has a plugin.yaml. None takes it away."""
        return self._do("LinkTool", tool=name, path=path)

    def __getitem__(self, name: str) -> Tool:
        return Tool(name, self._session)

    def __getattr__(self, name: str) -> Tool:
        if name.startswith("_"):
            raise AttributeError(name)
        return self[name]

    def __dir__(self) -> list[str]:
        return [*super().__dir__(), *(one["name"] for one in self.list())]

    # Last, because its name hides the word list for all that follows.
    def list(self) -> list[dict]:
        return self._do("ListTools")["tools"]
