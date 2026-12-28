"""Projects from the command line. Each command is a program of its own, so all it knows comes from the files."""

import os
import pty
import re
import select
import subprocess
import sys
import time
from pathlib import Path

import pytest
import typer
import yaml
from matrix import _core
from matrix.cli.main import app
from matrix.cli.table import OWN, VERBS

import matrix as mx

INFOS = {info["name"]: info for info in _core.list_commands()}
COARSE = ("--size", "20 mm", "--max-change", "2 mm")


@pytest.fixture
def leg(command, femur, tmp_path):
    """A project with one bone. Gives a function that runs a command in its folder."""
    assert command("new", "leg").code == 0
    folder = tmp_path / "leg.matrix"

    def run(*words, **more):
        return command(*words, folder=folder, **more)

    assert run("import", femur, "--units", "mm", "--kind", "bone", "--name", "femur").code == 0
    run.folder = folder
    return run


def items(leg) -> dict[str, str]:
    return {one["name"]: one["state"] for one in leg("info", "--json").json["items"]}


def test_every_command_of_the_core_has_its_word():
    """Part of TST-CORE-111: the command line."""
    reached = {command for verb in VERBS.values() for command in verb.commands}
    reached |= {command for commands in OWN.values() for command in commands}
    assert INFOS["SaveProject"]["command_line"] == "automatic after each command"
    assert reached == INFOS.keys() - {"SaveProject"}


@pytest.mark.parametrize("name", sorted(INFOS.keys() - {"SaveProject", "OpenProject"}))
def test_the_planned_words_exist(name):
    """The command that the plan and the window show is there, with these options."""
    _, *words = INFOS[name]["command_line"].split()
    known = typer.main.get_command(app)
    while words and hasattr(known, "commands"):
        known = known.commands[words.pop(0)]
    options = {option for one in known.params for option in one.opts}
    assert {word for word in words if word.startswith("-") and word != "--"} <= options
    assert known.help


def test_a_bone_from_a_file_to_a_result(command, leg, femur, tmp_path):
    """Part of TST-CORE-112 and TST-CORE-113: with single commands only, and without a screen."""
    alone = command()
    assert alone.code == 2 and "no screen" in alone.out and "\n  import " in alone.out
    assert command("leg.matrix").code == 2

    assert leg("mesh", "femur", *COARSE).code == 0
    assert leg("study", "new", "stance", "--part", "femur", "--mesh", "femur mesh").code == 0
    assert leg("check", "stance").out.strip() == "Ready to run"
    ran = leg("run", "stance", "--json")
    assert ran.code == 0 and ran.json["state"] == "ok"
    assert items(leg) == {"femur": "ok", "femur mesh": "ok", "stance": "ok", "stance 1": "ok"}

    # A study stands for its last run.
    read = leg("results", "stance", "--json").json
    assert {"movement", "von Mises stress"} <= {one["name"] for one in read["fields"]}
    found = leg("results", "run-1", "--find", "von Mises stress", "--largest", 1, "--json").json["places"]
    assert found[0]["value"] == ran.json["summary"]["results"]["largest_von_mises_Pa"]
    assert found[0]["value"] == pytest.approx(mx.open_run(ran.json["folder"]).field("von Mises stress").max())
    checked = leg("results", "stance", "--checks", "--json")
    assert checked.code == 0 and checked.json["passed"] is True
    plotted = leg("plot", "stance", "--value", "von Mises stress", "--count", 5, "--json").json
    assert sum(plotted["y"][0]["values"]) == read["elements"]
    assert "NORMALTERMINATION" in leg("logs", "stance").out.replace(" ", "")
    assert "NORMALTERMINATION" in leg("logs", "stance", "--follow").err.replace(" ", "")  # over already, so it ends at once
    assert leg("compare", "stance", "stance 1", "--json").json["same_mesh"] is True

    drawn = leg("results", "stance", "--picture", "bone.png", "--size", "200 x 150")
    assert drawn.code == 0, drawn.err
    assert (leg.folder / "bone.png").read_bytes().startswith(b"\x89PNG")
    again = leg("results", "stance", "--picture", "bone.png")
    assert again.code == 2 and "E-DECLINED" in again.err  # it is there already

    # The same steps in Python give the same files.
    with mx.new(tmp_path / "other" / "leg") as other:
        other.import_file(femur, units="mm", kind="bone", name="femur")
        other["femur"].mesh(size="20 mm", max_change="2 mm")
        other.add_study("stance", "femur", mesh="femur mesh")
        assert (other.folder / "studies/stance.yaml").read_bytes() == (leg.folder / "studies/stance.yaml").read_bytes()


def test_a_run_goes_on_by_itself(leg, place):
    leg("mesh", "femur", *COARSE)
    leg("study", "new", "stance", "--part", "femur", "--mesh", "femur mesh")
    leg("set", "stance.steps[0].settings.steps=400")
    assert "matrix watch run-1" in leg("run", "stance", "--no-wait").out
    assert leg("status", "--json").json["runs"][0]["state"] in ("waiting", "running")
    assert leg("stop", "stance", "--json").json["state"] == "stopped"
    watched = leg("watch", "stance")
    assert watched.code == 4 and "stopped" in watched.err

    leg("set", "stance.steps[0].settings.steps=1")
    leg("run", "stance", "--no-wait")
    assert leg("watch", "stance").code == 0
    assert items(leg)["stance 2"] == "ok"

    leg("set", "stance.steps[0].conditions[1].value=[0 N, 0 N, -100 MN]")
    crushed = leg("run", "stance", "--json")
    assert crushed.code == 4 and crushed.json["code"] == "E-CONVERGE"
    assert items(leg)["stance 3"] == "failed"


def test_changes_are_kept_and_go_back(leg, command, tmp_path):
    before = (leg.folder / "project.yaml").read_bytes()
    for words in (("set", "hand_load=20 N", "--meaning", "in the hand"), ("set", "project.author=Zoë"),
                  ("set", "femur.density=1900 kg/m^3"), ("tag", "femur", "left", "leg"), ("rename", "femur", "thigh"),
                  ("comment", "thigh", "look here"), ("material", "edit", "bone", "density=1900 kg/m^3"),
                  ("material", "set", "thigh", "bone"), ("suppress", "thigh"), ("duplicate", "thigh", "other")):  # fmt: skip
        done = leg(*words)
        assert done.code == 0, (words, done.err)
    settings = yaml.safe_load((leg.folder / "project.yaml").read_text("utf-8"))
    assert settings["author"] == "Zoë" and settings["parameters"]["hand_load"]["value"] == "20 N"
    assert leg("unit", "2 * hand_load", "kN", "--json").json["value"] == pytest.approx(0.04)
    lines = leg("history", "--json").json["lines"]
    assert len(lines) == 12 and {line["source"] for line in lines} == {"command line"}

    script = tmp_path / "again.py"
    script.write_text(leg("history", "--as-python").out, "utf-8")
    assert command("python", script, "again").code == 0
    assert (tmp_path / "again.matrix/project.yaml").read_bytes().replace(b"name: again", b"name: leg") == (
        leg.folder / "project.yaml").read_bytes()  # fmt: skip

    after = (leg.folder / "project.yaml").read_bytes()
    assert leg("undo", 10).code == 0
    assert (leg.folder / "project.yaml").read_bytes() == before
    assert leg("redo", 10).code == 0
    assert (leg.folder / "project.yaml").read_bytes() == after


def test_nothing_is_lost_when_saving_is_on_request(leg):
    leg("settings", "set", "saving.mode=on_request")
    assert leg("settings", "get", "saving.mode", "--json").json["value"] == "on_request"
    leg("set", "hand_load=20 N")
    assert leg("info", "--json").json["parameters"][0]["value"] == 20
    leg("undo")
    assert leg("info", "--json").json["parameters"] == []
    leg("settings", "reset", "saving.mode")
    assert leg("settings", "list", "--changed", "--json").json["settings"] == []


def test_deleting_and_replacing_need_a_yes(leg, command, femur, tmp_path):
    refused = leg("delete", "femur")
    assert refused.code == 2 and "E-DECLINED" in refused.err and "--yes" in refused.err
    assert items(leg) == {"femur": "ok"}

    kept = tmp_path / "kept.stl"
    kept.write_text("mine")
    settings = tmp_path / "kept.yaml"
    settings.write_text("mine")
    for words in (("export", "femur", kept), ("convert", femur, kept, "--units", "mm"),
                  ("repair", femur, "-o", kept, "--units", "mm"), ("settings", "export", settings), ("settings", "reset")):  # fmt: skip
        assert leg(*words).code == 2, words
    assert kept.read_text() == settings.read_text() == "mine"

    assert leg("export", "femur", kept, "--yes").code == 0
    assert mx.check(kept, unit="m").closed
    assert leg("delete", "femur", "--yes").code == 0
    assert items(leg) == {}


def test_mistakes_say_what_to_do(leg, command, femur, tmp_path):
    outside = command("info")
    assert outside.code == 2 and "matrix new" in outside.err
    for words, told in (
        (("rename", "fmur", "x"), 'Did you mean "femur"?'),
        (("set", "hand_load"), "NAME=VALUE"),
        (("set", "hand_load=20 apples"), "E-"),
        (("mesh", "femur", "--size", "2 N"), "E-UNIT"),
        (("mesh", "femur", "-o", "x.msh"), "E-READ"),
        (("mesh", femur, femur, "-o", "x.msh"), "one file"),
        (("import", tmp_path / "none.stl"), "E-"),
        (("study", "new", "x", "--part", "nobody"), "E-NOTFOUND"),
        (("results", "femur"), "no run"),
        (("results", "femur", "--checks", "--above", "1 MPa"), 'no input "above"'),
        (("tool", "describe", "febio", "neo-Hokean"), "neo-Hookean"),
        (("tool", "call", "febio", "x", "--name"), "--NAME VALUE"),
        (("undo", "99"), "E-"),
        (("trust", "nowhere"), "E-NOTFOUND"),
    ):
        done = leg(*words)
        assert done.code in (1, 2) and told in done.err and "Traceback" not in done.err, (words, done.err)
    as_json = leg("rename", "fmur", "x", "--json")
    assert as_json.code == 2 and as_json.json["code"] == "E-NOTFOUND" and as_json.json["fix"]
    assert leg("info", "--json").json["items"][0]["name"] == "femur"


def test_a_project_that_is_open_elsewhere(leg, femur):
    """The window has it, for example. Work that needs no project goes on."""
    with mx.open(leg.folder):
        assert leg("set", "a=1").code == 1 and "E-LOCKED" in leg("set", "a=1").err
        goes_on = leg("unit", "1 m", "mm")
        assert goes_on.code == 0 and "without the project" in goes_on.err
        assert leg("check", femur, "--units", "mm").code == 0


def test_every_function_of_a_tool(leg, command, tmp_path):
    found = leg("tool", "search", "neo-hookean", "--tool", "febio", "--json").json["features"]
    assert "neo-Hookean" in [one["name"] for one in found]
    assert "febio" in [one["name"] for one in leg("tool", "list", "--json").json["tools"]]
    name = "solver/solid.dtol"
    standard = leg("tool", "get", "febio", name, "--json").json["value"]
    assert leg("tool", "set", "febio", f"{name}=1e-6").code == 0
    assert leg("tool", "get", "febio", name, "--json").json["value"] == 1e-6 != standard
    leg("tool", "set", "febio", name)
    assert leg("tool", "get", "febio", name, "--json").json["value"] == standard
    mx.mesh(leg.folder / "geometry/fj3365.obj", tmp_path / "bone.vtu", unit="mm", size="20 mm", max_change="2 mm")
    call = ("tool", "call", "paraview", "Elevation", "--source", "bone.vtu", "--output", "points.csv")
    assert command(*call, "--LowPoint", "0, 0, 0", "--HighPoint=0, 0, 1").code == 0
    assert "Elevation" in (tmp_path / "points.csv").read_text().splitlines()[0]
    assert command(*call).code == 2  # it is there already
    wrong = command(*call, "--yes", "--LowPont", "0, 0, 0")
    assert wrong.code == 2 and "LowPoint" in wrong.err
    assert "--epsr" in command("exec", "ftetwild", "--", "--help").out
    assert command("exec", "febio", "--", "-i", "none.feb").code == 4


def test_scripts_and_the_console(leg, command, tmp_path):
    script = leg.folder / "count.py"
    script.write_text("import sys\nprint(len(project.parts), mx.current().folder == project.folder, sys.argv[1:])\n")
    assert leg("python", "count.py", "a", "--b").out.strip() == "1 True ['a', '--b']"
    assert "[<part femur>]" in leg("python", typed="project.parts\n").out
    assert "None" in command("python", typed="print(project)\n").out

    # A project of someone else may bring scripts, and they do not run before the user has said so.
    leg("trust", "--no-trusted")
    refused = leg("python", "count.py")
    assert refused.code == 2 and "matrix trust" in refused.err and refused.out == ""

    (tmp_path / "wrong.py").write_text("import matrix as mx\nmx.check('none.stl')")
    wrong = command("python", "wrong.py")
    assert wrong.code == 1 and "E-READ" in wrong.err and "Traceback" not in wrong.err
    assert command("python", "none.py").code == 2


def at_a_terminal(folder: Path, answer: str, *words) -> str:
    """Runs a command as a person does, and types the answer to its question."""
    ours, theirs = pty.openpty()
    environment = os.environ | {f"XDG_{name}_HOME": str(folder.parent / "own-config") for name in ("CONFIG", "STATE")}
    running = subprocess.Popen([sys.executable, "-m", "matrix", *map(str, words)], cwd=folder, env=environment,
                               stdin=theirs, stdout=theirs, stderr=theirs)  # fmt: skip
    os.close(theirs)
    told, until, typed = "", time.monotonic() + 60, False
    while time.monotonic() < until and (running.poll() is None or select.select([ours], [], [], 0)[0]):
        if select.select([ours], [], [], 0.2)[0]:
            try:
                told += os.read(ours, 4096).decode()
            except OSError:
                break  # the program has ended
        if not typed and re.search(r"(\[y/N\]|Unit): ?$", told):
            os.write(ours, f"{answer}\n".encode())
            typed = True
    running.wait(10)
    os.close(ours)
    return told


def test_a_person_is_asked(leg, femur):
    assert "Delete femur?" in at_a_terminal(leg.folder, "n", "delete", "femur")
    assert items(leg) == {"femur": "ok"}
    at_a_terminal(leg.folder, "y", "delete", "femur")
    assert items(leg) == {}
    assert "does not say its unit" in at_a_terminal(leg.folder, "mm", "import", femur, "--name", "again")
    assert items(leg) == {"again": "ok"}
