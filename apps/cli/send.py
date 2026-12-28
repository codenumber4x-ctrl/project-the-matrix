"""Sends commands to the core: finds the project of the current folder, asks, and shows progress."""

from pathlib import Path
from typing import Any

from matrix import _core
from matrix.cli import output
from matrix.errors import MatrixError

INFOS = {info["name"]: info for info in _core.list_commands()}
STAYS_CLOSED = {"NewProject", "OpenProject"}  # they choose a project themselves


def inputs_of(command: str) -> dict[str, dict]:
    return {one["name"]: one for one in INFOS[command]["inputs"]}


def project_folder(start: Path | None = None) -> Path | None:
    """The folder that holds a project.yaml: the current one, or one above it."""
    here = (start or Path.cwd()).resolve()
    return next((folder for folder in (here, *here.parents) if (folder / "project.yaml").is_file()), None)


def open_session(command: str) -> Any:
    """With the project of the current folder, if there is one and the command can use it."""
    info, folder = INFOS[command], project_folder()
    session = _core.Session("command line")
    if command in STAYS_CLOSED or info["group"] == "One file, no project":
        return session
    if folder is None:
        if info["needs_project"]:
            raise MatrixError("E-NOTFOUND", "There is no project in this folder",
                              "Go into the folder of a project, or make one: matrix new NAME")  # fmt: skip
        return session
    try:
        output.print_warnings(session.open(folder)[1])
    except MatrixError as error:
        if info["needs_project"]:
            raise
        output.say(f"Goes on without the project. {error}")
    return session


def question_for(command: str, inputs: dict) -> str:
    """What a command would delete or replace. Those with an input "yes" find that out themselves."""
    if command == "DeleteItem":
        return f"Delete {inputs['item']}?"
    if command == "OpenProject" and "autosave" in inputs:
        return f"Replace the files of {inputs['path']} with an automatic save?"
    if command == "UserSettings" and inputs.get("reset") and "name" not in inputs:
        return "Set all your settings back?"
    file = inputs.get("target") or inputs.get("export")
    return f"Replace {file}?" if file and "yes" not in inputs_of(command) and Path(file).exists() else ""


def ask_more(error: MatrixError, command: str, given: dict, as_json: bool) -> dict:
    """The input that would put a mistake right, from a person."""
    if as_json or not output.is_person():
        return {}
    known = inputs_of(command)
    if "does not say its unit" in error.text and "units" in known:
        return {"units": output.ask_text(f"{error}\nUnit")}
    if error.code == "E-DECLINED" and "yes" in known and not given.get("yes"):
        output.ask(f"{error.text}. Go on?", False)
        return {"yes": True}
    return {}


def send(command: str, inputs: dict, as_json: bool = False, yes: bool = False) -> tuple[dict, list]:
    """One command, with its question beforehand. Gives the answer and the warnings."""
    if question := question_for(command, inputs):
        output.ask(question, yes)
    session = open_session(command)
    try:
        answer = execute(session, command, inputs, as_json)
        if INFOS[command]["changes_project"] or command in ("Undo", "Redo"):
            save(session)
        return answer
    finally:
        session.close()


def execute(session: Any, command: str, inputs: dict, as_json: bool) -> tuple[dict, list]:
    """Asks for what is missing, where a person can answer."""
    told = [""]

    def progress(share: float, text: str) -> None:
        is_solver = command == "RunStudy" and "\n" in text  # its messages are long. watch and logs show them
        if text != told[0] and not is_solver:
            told[0] = text
            output.say(text)

    while True:
        try:
            return session.execute(command, inputs, progress)
        except MatrixError as error:
            if not (more := ask_more(error, command, inputs, as_json)):
                raise
            inputs = inputs | more


def save(session: Any) -> None:
    """Each command ends the program, so nothing may stay unsaved, also when the user saves on request."""
    if session.is_open and session.execute("UserSettings", {"name": "saving.mode"})[0]["value"] == "on_request":
        session.execute("SaveProject")
