"""The project as Python sees it. Plain values go in and out, and each mistake is a MatrixError."""

import json
import subprocess
import sys
import threading
from pathlib import Path

import pytest
from matrix import MatrixError, _core

STUDY = "format: 1\nstudy: lift  # the first one\nsteps:\n  - {id: press, value: 20 N}  # in the hand\n"


@pytest.fixture(autouse=True)
def own_settings(tmp_path, monkeypatch):
    """Settings and logs of the user stay as they are."""
    monkeypatch.setenv("XDG_CONFIG_HOME", str(tmp_path / "config"))
    monkeypatch.setenv("XDG_STATE_HOME", str(tmp_path / "state"))


@pytest.fixture
def session(tmp_path):
    session = _core.Session("python")
    session.execute("NewProject", {"path": tmp_path / "arm"})
    yield session
    session.close()


def texts(folder) -> dict[str, bytes]:
    """The files of the project, without the automatic saves in its cache."""
    names = [path.relative_to(folder) for path in Path(folder).rglob("*.yaml")]
    return {str(name): (Path(folder) / name).read_bytes() for name in names if name.parts[0] != "cache"}


def test_values_go_in_and_come_out(session):
    session.execute("SetParameter", {"name": "hand_load", "value": "20 N", "meaning": "weight in the hand"})
    session.execute("SetParameter", {"name": "both_hands", "value": "2 * hand_load"})
    session.execute("SetProjectSettings", {"author": "Zoë", "private": True})
    assert session.settings()["author"] == "Zoë" and session.settings()["private"] is True
    answer, warnings = session.execute("ConvertUnit", {"value": "30 N/cm2", "unit": "MPa"})
    assert answer["value"] == pytest.approx(0.3) and warnings == []


def test_undo_in_python_gives_the_earlier_files(session):
    before = texts(session.folder)
    session.execute("SetParameter", {"name": "hand_load", "value": "20 N"})
    after = texts(session.folder)
    assert after != before and session.can_undo and not session.can_redo
    session.undo()
    assert texts(session.folder) == before and session.can_redo
    session.redo()
    assert texts(session.folder) == after
    last = session.history()[-1]
    assert (last["command"], last["source"], last["undone"]) == ("SetParameter", "python", False)
    assert last["inputs"] == {"name": "hand_load", "value": "20 N"}


def test_a_mistake_has_a_code_and_a_fix(session):
    with pytest.raises(MatrixError) as wrong:
        session.execute("RenameItm", {})
    assert wrong.value.code == "E-INPUT" and "RenameItem" in str(wrong.value)
    with pytest.raises(MatrixError) as wrong:
        session.execute("SetParameter", {"name": "load", "valeu": "20 N"})
    assert wrong.value.code == "E-INPUT" and 'Did you mean "value"?' in wrong.value.text
    with pytest.raises(TypeError):
        session.execute("SetParameter", {"name": object()})


def test_a_second_session_cannot_change_the_project(session):
    other = _core.Session("python")
    with pytest.raises(MatrixError) as wrong:
        other.open(session.folder)
        other.execute("SetParameter", {"name": "load", "value": "1 N"})
    assert wrong.value.code == "E-LOCKED"


def test_listeners_hear_changes_from_any_thread(session):
    heard = []
    token = session.subscribe(lambda command, items: heard.append(command))
    work = [
        threading.Thread(target=session.execute, args=("SetParameter", {"name": f"p{i}", "value": f"{i} N"}))
        for i in range(8)
    ]
    for thread in work:
        thread.start()
    for thread in work:
        thread.join(30)
    assert heard == ["SetParameter"] * 8
    session.unsubscribe(token)
    session.undo()
    assert len(heard) == 8


def run_python(code: str, *arguments) -> subprocess.CompletedProcess:
    return subprocess.run([sys.executable, "-c", code, *map(str, arguments)], capture_output=True, text=True, timeout=60)


def test_undo_from_a_new_process(session):
    folder = session.folder
    before = texts(folder)
    session.execute("SetParameter", {"name": "hand_load", "value": "20 N"})
    session.close()
    done = run_python("import sys; from matrix import _core; s = _core.Session(); s.open(sys.argv[1]); s.undo()", folder)
    assert done.returncode == 0, done.stderr
    assert texts(folder) == before


def test_the_history_script_makes_the_same_project(session, tmp_path):
    """Part of TST-CORE-110."""
    session.execute("SetParameter", {"name": "hand_load", "value": "20 N"})
    session.execute("SetProjectSettings", {"description": 'two "words"\nand a line', "units": {"length": "mm"}})
    session.execute("SetParameter", {"name": "both", "value": "2 * hand_load"})
    script = session.execute("ShowHistory", {"as_python": True})[0]["python"]
    first = session.folder
    wanted = texts(first)
    session.close()
    first.rename(tmp_path / "first.matrix")
    done = run_python(script, first)
    assert done.returncode == 0, done.stderr
    assert texts(first) == wanted


def test_a_study_keeps_its_comments(session):
    (session.folder / "studies").mkdir(exist_ok=True)
    (session.folder / "studies/lift.yaml").write_text(STUDY)
    session.execute("SetValue", {"item": "lift", "name": "steps[0].value", "value": "30 N"})
    assert (session.folder / "studies/lift.yaml").read_text() == STUDY.replace("20 N", "30 N")
    session.undo()
    assert (session.folder / "studies/lift.yaml").read_text() == STUDY


def test_each_command_has_help_and_ways_to_reach_it():
    commands = {command["name"]: command for command in _core.list_commands()}
    assert {"NewProject", "OpenProject", "SetValue", "Undo", "TakeItems", "UserSettings"} <= commands.keys()
    for name, command in commands.items():
        assert command["label"] and command["help"] and command["group"], name
        for given in command["inputs"]:
            assert given["help"] and (given["kind"] != "choice" or given["choices"]), (name, given["name"])
    json.dumps(list(commands.values()))
    assert _core.shared_session() is None


LONG_WORK = """
import os, signal, sys, threading
from matrix import _core
session = _core.Session()
threading.Timer(0.3, os.kill, (os.getpid(), signal.SIGINT)).start()
try:
    while True:
        session.execute("ConvertUnit", {"value": "1 m", "unit": "mm"})
except KeyboardInterrupt:
    print("ended")
"""


def test_ctrl_c_ends_work():
    done = run_python(LONG_WORK)
    assert done.stdout == "ended\n", done.stderr
