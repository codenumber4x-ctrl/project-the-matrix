"""matrix COMMAND: reads the command, calls Python, and prints the answer."""

import signal
from collections.abc import Iterator
from contextlib import contextmanager
from typing import Annotated

import typer

from matrix.cli import output, verbs
from matrix.errors import MatrixError

app = typer.Typer(
    help="Meshes shapes and solves studies of bodies. Exit codes: 0 good, 1 fault, 2 wrong command, "
    "3 a check failed, 4 a solver failed, 5 a tool is missing.",
    add_completion=False, pretty_exceptions_enable=False, rich_markup_mode=None,
)  # fmt: skip

Json = Annotated[bool, typer.Option("--json", help="Output for other programs")]
Units = Annotated[str | None, typer.Option("--units", help="Unit of the shape file: mm, cm, m, or inch")]


@contextmanager
def told(as_json: bool) -> Iterator[None]:
    """Turns an error into its text and exit code."""
    try:
        yield
    except MatrixError as error:
        output.print_error(error, as_json)
        raise typer.Exit(output.exit_code(error)) from None


@app.callback(invoke_without_command=True)
def start(context: typer.Context) -> None:
    if context.invoked_subcommand is None:
        print("The window does not exist yet. These commands do:\n")
        print(context.get_help())
        raise typer.Exit(2)


@app.command()
def check(file: Annotated[str, typer.Argument(help="An .stl, .obj, or .msh file, or a study")],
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
def mesh(file: Annotated[str, typer.Argument(help="An .stl or .obj file")],
         target: Annotated[str, typer.Option("--output", "-o", help="New file: .msh for Gmsh, .vtu for ParaView")],
         units: Units = None,
         size: Annotated[str | None, typer.Option(help='Length of element edges, such as "3 mm"')] = None,
         max_change: Annotated[str | None, typer.Option(help='How far the skin may move, such as "0.5 mm"')] = None,
         cores: Annotated[int, typer.Option(min=1)] = 1,
         limit: Annotated[str, typer.Option("--time", help="Longest time for the mesher")] = "10 min",
         json: Json = False) -> None:  # fmt: skip
    """Fills a shape with elements. The shape itself stays as it is."""
    with told(json):
        value, text = verbs.do_mesh(file, target, output.ask_unit(units, file, json), size, max_change, cores, limit)
        output.print_result(value, json, text)


@app.command("run")
def run_study(study: Annotated[str, typer.Argument(help="A study file, or its name in studies/")],
        folder: Annotated[str | None, typer.Option("--output", "-o", help="New folder. Else one is made in runs/")] = None,
        cores: Annotated[int | None, typer.Option(min=1, help="In place of the study's number")] = None,
        mesh: Annotated[str | None, typer.Option(help="A finished .msh file. Makes the run repeatable")] = None,
        json: Json = False) -> None:  # fmt: skip
    """Checks a study, meshes, solves, and writes a folder with the results."""
    with told(json):
        value, text = verbs.do_run(study, folder, cores, mesh)
        output.print_result(value, json, text)


@app.command()
def doctor(json: Json = False) -> None:
    """Shows which tools and shapes are here, and how to get the others."""
    with told(json):
        value, text, code = verbs.do_doctor()
        output.print_result(value, json, text)
        raise typer.Exit(code)


def stop(number: int, frame: object) -> None:
    """Asked to end, by a cluster for example. Leaving this way also ends the mesher or solver."""
    raise SystemExit(128 + number)


def run(arguments: list[str] | None = None) -> int:
    """Finds the command, runs it, returns an exit code."""
    for number in (signal.SIGTERM, signal.SIGHUP):
        signal.signal(number, stop)
    try:
        app(arguments, prog_name="matrix")
    except SystemExit as end:
        return end.code if isinstance(end.code, int) else 1
    return 0
