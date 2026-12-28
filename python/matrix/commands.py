"""Sends commands to the open project. All that Python and the command line do goes this way."""

import warnings
from collections.abc import Callable
from functools import cache
from pathlib import Path
from typing import Any

from matrix import _core
from matrix.errors import MatrixError

Say = Callable[[str], None]  # gets a line of text at each step of long work

OWN_FILES = (str(Path(__file__).parent),)  # a warning names the line of the user
_opened: Any = None  # the session of the project that was opened last


@cache
def _without_project() -> Any:
    return _core.Session("python")


def current_session() -> Any:
    """That of the window, or of the project that was opened last, or one without a project."""
    if shared := _core.shared_session():
        return shared
    return _opened if _opened is not None and _opened.is_open else _without_project()


def keep_session(session: Any) -> None:
    global _opened
    _opened = session


class Commands:
    """Whatever sends commands: to the given session, or else to the current one."""

    def __init__(self, session: Any = None):
        self._session = session

    def _do(self, command: str, *, _say: Say | None = None, **inputs: Any) -> dict:
        """Inputs that are None count as left out. Warnings become warnings of Python."""
        session = self._session or current_session()
        progress = (lambda share, text: _say(text)) if _say else None
        value, notes = session.execute(command, {name: one for name, one in inputs.items() if one is not None}, progress)
        for note in notes:
            warnings.warn(f"{note.text}. {note.fix}", skip_file_prefixes=OWN_FILES)
        return value


def finished(run: dict) -> dict:
    """The answer about a run. A run that failed is a mistake of the user or the solver, so it is raised."""
    if error := run["error"]:
        raise MatrixError(error["code"], error["text"], error["fix"])
    return run


class UserSettings(Commands):
    """Your own settings: mx.settings["saving.mode"] = "on_request". Deleting one brings the default back."""

    def __getitem__(self, name: str) -> Any:
        return self._do("UserSettings", name=name)["value"]

    def __setitem__(self, name: str, value: Any) -> None:
        self._do("UserSettings", name=name, value=value)

    def __delitem__(self, name: str) -> None:
        self._do("UserSettings", name=name, reset=True)

    def search(self, words: str = "", changed: bool = False) -> list[dict]:
        """All settings with these words, with their help. `changed` leaves out those with the default value."""
        return self._do("UserSettings", search=words, changed=changed)["settings"]

    def export(self, path: str | Path) -> None:
        self._do("UserSettings", export=path)

    def import_file(self, path: str | Path) -> None:
        self._do("UserSettings", **{"import": path})


class Q(Commands):
    """A value with a unit, or a formula: mx.Q("30 N/cm2").to("MPa"). It may use parameters of the project."""

    def __init__(self, text: str, session: Any = None):
        super().__init__(session)
        self._text = text

    def __repr__(self) -> str:
        return f"Q({self._text!r})"

    def to(self, unit: str) -> float:
        return self._do("ConvertUnit", value=self._text, unit=unit)["value"]


def show(file: str | Path) -> dict:
    """Says what any file that ParaView reads holds. The window also draws it."""
    return Commands()._do("ViewFile", file=file)


def looks() -> dict:
    """Looks of materials, lights, views, and renderers to choose from."""
    return Commands()._do("ListLooks")


def doctor() -> dict:
    """The tools, shapes, and free disk space of this computer, and how to get what is missing."""
    return Commands()._do("CheckComputer")
