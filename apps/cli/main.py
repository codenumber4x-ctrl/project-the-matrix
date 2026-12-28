"""matrix COMMAND: reads the command, calls Python, and prints the answer."""

import signal
import sys
from pathlib import Path
from typing import Annotated

import typer

from matrix.cli import output, script, verbs
from matrix.cli.answers import show
from matrix.cli.build import add_commands
from matrix.cli.output import told
from matrix.cli.send import project_folder, send

app = typer.Typer(
    help="Simulates bodies: shapes, meshes, studies, runs, and results. `matrix FILE` opens a project in the window. All "
    "other commands use the project of the current folder. Exit codes: 0 good, 1 fault, 2 wrong command, 3 a check "
    "failed, 4 a solver failed, 5 a tool is missing.",
    add_completion=False, pretty_exceptions_enable=False, rich_markup_mode=None,
)  # fmt: skip

Json = Annotated[bool, typer.Option("--json", help="Output for other programs")]
Units = Annotated[str | None, typer.Option("--units", help="Unit of the shape file: mm, cm, m, or inch")]


@app.callback(invoke_without_command=True)
def start(context: typer.Context) -> None:
    if context.invoked_subcommand is None:
        explain_window(context, None)


def explain_window(context: typer.Context, project: str | None) -> None:
    """Opens the window. Where that is not possible, says why and lists the commands."""
    print(script.open_window(project) + "\n")
    print(context.find_root().get_help())
    raise typer.Exit(2)


@app.command("open", hidden=True)
def open_project(context: typer.Context, path: str, autosave: Annotated[str | None, typer.Option()] = None,
                 yes: Annotated[bool, typer.Option("--yes")] = False, json: Json = False) -> None:  # fmt: skip
    """Opens a project in the window, or with --autosave TIME or latest goes back to an automatic save first."""
    with told(json):
        inputs = {"path": path} | ({"autosave": autosave} if autosave else {})
        value, notes = send("OpenProject", inputs, json, yes)
        if autosave:
            return show("OpenProject", value, notes, json)
    explain_window(context, value["folder"])


@app.command()
def check(file: Annotated[str, typer.Argument(help="A shape, a mesh, a study file, or a study of the project")],
          units: Units = None, json: Json = False) -> None:  # fmt: skip
    """Says what is wrong with a shape, a mesh, or a study. Changes nothing, and meshes and solves nothing."""
    with told(json):
        if verbs.is_study(file):
            value, text, code = verbs.do_check_study(file)
        else:
            value, text, code = verbs.do_check_file(file, output.ask_unit(units, file, json))
        output.print_result(value, json, text)
        raise typer.Exit(code)


@app.command()
def mesh(shapes: Annotated[list[str] | None, typer.Argument(help="A file, or parts of the project. All parts if left out")] = None,
         target: Annotated[str | None, typer.Option("--output", "-o", help="New file for the mesh of a file: .msh for Gmsh, "
                                                    ".vtu for ParaView")] = None,
         units: Units = None,
         size: Annotated[str | None, typer.Option(help='Length of element edges, such as "3 mm"')] = None,
         max_change: Annotated[str | None, typer.Option(help='How far the skin may move, such as "0.5 mm"')] = None,
         again: Annotated[bool, typer.Option("--again", help="Meshes the skin of the mesh of a part with these settings")] = False,
         mesher: Annotated[str | None, typer.Option(help="The program that makes the mesh")] = None,
         options: Annotated[str | None, typer.Option(help="Settings of the mesher itself, such as coarsen=true")] = None,
         cores: Annotated[int, typer.Option(min=1)] = 1,
         limit: Annotated[str, typer.Option("--time", "--limit", help="Longest time for the mesher")] = "10 min",
         json: Json = False) -> None:  # fmt: skip
    """Fills a file, or parts of the project, with elements. The shape itself stays as it is."""
    settings = {"size": size, "max_change": max_change, "mesher": mesher, "options": options, "cores": cores, "limit": limit}
    with told(json):
        if target:
            value, text = verbs.do_mesh(shapes, target, units, settings, json)
            output.print_result(value, json, text)
        else:
            show(*verbs.do_mesh_parts(shapes, again, settings, json), json)


@app.command("run")
def run_study(study: Annotated[str, typer.Argument(help="A study of the project, a study file, or its name in studies/")],
        folder: Annotated[str | None, typer.Option("--output", "-o", help="New folder, for a study without a project. "
                                                   "Else one is made in runs/")] = None,
        cores: Annotated[int | None, typer.Option(min=1, help="In place of the study's number")] = None,
        mesh: Annotated[str | None, typer.Option(help="A finished .msh file. Makes the run repeatable")] = None,
        allow_holes: Annotated[bool, typer.Option("--allow-holes", help="Run although the shape has holes")] = False,
        wait: Annotated[bool, typer.Option("--wait/--no-wait", help="Without waiting, the run goes on by itself")] = True,
        json: Json = False) -> None:  # fmt: skip
    """Checks a study, meshes, solves, and keeps the results in a folder of their own."""
    with told(json):
        in_project = project_folder() is not None
        if in_project or not wait:
            inputs = {"study": study if in_project else verbs.study_file(study), "folder": folder, "cores": cores, "mesh": mesh,
                      "allow_holes": allow_holes or None, "wait": None if wait else False}  # fmt: skip
            given = {name: value for name, value in inputs.items() if value is not None}
            show("RunStudy", *send("RunStudy", given, json), json)
        else:
            value, text = verbs.do_run(study, folder, cores, mesh, allow_holes)
            output.print_result(value, json, text)


@app.command()
def logs(run: Annotated[str, typer.Argument(help="A run of the project, a study for its last run, or the folder of a run")],
         follow: Annotated[bool, typer.Option("--follow", help="Goes on until the run is over")] = False,
         json: Json = False) -> None:  # fmt: skip
    """Prints all that a run and its solver have said so far."""
    with told(json):
        value = script.do_log(run)
        if follow:
            output.say(value["log"])
            return show("WatchRun", *send("WatchRun", {"run": run}, json), json)
        output.print_result(value, json, value["log"])


@app.command()
def doctor(json: Json = False) -> None:
    """Shows which tools and shapes are here, and how to get the others."""
    with told(json):
        value, text, code = verbs.do_doctor()
        output.print_result(value, json, text)
        raise typer.Exit(code)


@app.command(context_settings={"allow_interspersed_args": False})
def python(file: Annotated[str | None, typer.Argument(help="A script. Without one, a console opens")] = None,
           arguments: Annotated[list[str] | None, typer.Argument(help="For the script")] = None) -> None:  # fmt: skip
    """Runs a script, or opens a console, with `mx` and the `project` of the current folder."""
    with told(False):
        script.do_python(file, arguments or [])


add_commands(app)


def stop(number: int, frame: object) -> None:
    """Asked to end, by a cluster for example. Leaving this way also ends the mesher or solver."""
    raise SystemExit(128 + number)


def opens_a_project(word: str) -> bool:
    """matrix arm.matrix is short for matrix open arm.matrix."""
    names = {one.name for one in [*app.registered_commands, *app.registered_groups]}
    return word not in names and (word.endswith(".matrix") or (Path(word) / "project.yaml").is_file())


def run(arguments: list[str] | None = None) -> int:
    """Finds the command, runs it, returns an exit code."""
    for number in (signal.SIGTERM, signal.SIGHUP):
        signal.signal(number, stop)
    words = sys.argv[1:] if arguments is None else arguments
    if words and opens_a_project(words[0]):
        words = ["open", *words]
    try:
        app(words, prog_name="matrix")
    except SystemExit as end:
        return end.code if isinstance(end.code, int) else 1
    return 0
