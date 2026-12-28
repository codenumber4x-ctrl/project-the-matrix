"""Makes a command of Typer from each line of the table and what the core says about its inputs."""

import inspect
from collections.abc import Iterator
from typing import Annotated, Any

import typer

from matrix.cli import output
from matrix.cli.answers import show
from matrix.cli.send import INFOS, inputs_of, send
from matrix.cli.table import VERBS, Verb

GROUPS = {"camera": "Cameras, lights, and looks for pictures", "material": "Materials of the project and the library", "study": "Studies of the project", "region": "Named places on parts",
          "tool": "Every function and setting of the outside tools", "settings": "Your own settings"}  # fmt: skip


def all_inputs(verb: Verb) -> dict[str, dict]:
    """Of all its commands, and its own."""
    known: dict[str, dict] = {}
    for command in verb.commands:
        for name, one in inputs_of(command).items():
            help = known[name]["help"] if name in known else one["help"]
            known[name] = one | {"help": help if one["help"] in help else f"{help}. Or: {one['help']}"}
    own = {name: {"kind": kind, "help": text, "required": False, "standard": None} for name, (kind, text) in verb.extra.items()}
    return known | own


def help_of(one: dict) -> str:
    choices = f" One of: {', '.join(one['choices'])}." if one.get("choices") else ""
    standard = one["standard"]
    shown = "" if standard is None or isinstance(standard, bool) else f" Standard: {standard}"
    return one["help"].rstrip(".") + "." + choices + shown


def parameter(name: str, kind: Any, standard: Any = inspect.Parameter.empty) -> inspect.Parameter:
    return inspect.Parameter(name, inspect.Parameter.KEYWORD_ONLY, default=standard, annotation=kind)


def given_as(name: str, kind: Any, about: Any, needed: bool) -> inspect.Parameter:
    """The line under it keeps names apart that Python has for itself, such as `from` and `import`."""
    if needed:
        return parameter(name + "_", Annotated[kind, about])
    return parameter(name + "_", Annotated[kind | None, about], None)


def words(verb: Verb, known: dict[str, dict]) -> Iterator[inspect.Parameter]:
    """A word is needed if it, or one after it, is."""
    needed = [known[word.removesuffix("...")]["required"] for word in verb.words]
    for i, word in enumerate(verb.words):
        name, many = word.removesuffix("..."), word.endswith("...")
        one = known[name]
        about = typer.Argument(metavar=one["kind"] if name in verb.extra else name.upper(), help=help_of(one))
        yield given_as(name, list[str] if many else str, about, any(needed[i:]))


def options(verb: Verb, known: dict[str, dict]) -> Iterator[inspect.Parameter]:
    taken = {word.removesuffix("...") for word in verb.words}
    wanted = [name for name in known if name in verb.extra or verb.only is None or name in verb.only]
    for name in wanted:
        if name in taken:
            continue
        one, flag = known[name], "--" + name.replace("_", "-")
        if one["kind"] == "flag":
            both = f"{flag}/--no-{flag[2:]}" if one["standard"] is True else flag
            yield given_as(name, bool, typer.Option(both, help=help_of(one)), False)
        else:
            about = typer.Option(*verb.names.get(name, (flag,)), metavar=one["kind"].upper(), help=help_of(one))
            yield given_as(name, str, about, one["required"] and len(verb.commands) == 1)


def pairs(arguments: list[str]) -> dict[str, str]:
    """--niter 2 --Name=value"""
    found, left = {}, iter(arguments)
    for one in left:
        name, equals, value = one.removeprefix("--").partition("=")
        if not one.startswith("--") or not name or (not equals and (value := next(left, None)) is None):
            raise typer.BadParameter(f"{one} is not --NAME VALUE")
        found[name] = value
    return found


def make(verb: Verb) -> Any:
    known = all_inputs(verb)

    def do(context: typer.Context, json: bool, yes_: bool | None = None, **given: Any) -> None:
        inputs = {name.removesuffix("_"): value for name, value in given.items() if value not in (None, [])}
        for word in verb.words:
            if (name := word.removesuffix("...")) != word and known[name]["kind"] == "text" and name in inputs:
                inputs[name] = " ".join(inputs[name])
        if verb.free_options and context.args:
            inputs[verb.free_options] = pairs(context.args)
        if yes_ and "yes" in known:
            inputs["yes"] = True
        with output.told(json):
            command, inputs = verb.choose(inputs) if verb.choose else (verb.commands[0], inputs)
            show(command, *send(command, inputs, json, bool(yes_)), json)

    parameters = [parameter("context", typer.Context), *words(verb, known), *options(verb, known)]
    if verb.asks:
        parameters.append(parameter("yes_", Annotated[bool, typer.Option("--yes", help="Does not ask first")], False))
    parameters.append(parameter("json", Annotated[bool, typer.Option("--json", help="Output for other programs")], False))
    do.__signature__ = inspect.Signature(parameters)
    do.__annotations__ = {one.name: one.annotation for one in parameters}
    do.__doc__ = "\n\n".join(INFOS[command]["help"].rstrip(".") + "." for command in verb.commands)
    return do


def add_commands(app: typer.Typer) -> None:
    groups = {}
    for name, text in GROUPS.items():
        groups[name] = typer.Typer(help=text, no_args_is_help=True, rich_markup_mode=None)
        app.add_typer(groups[name], name=name)
    for name, verb in VERBS.items():
        group, _, word = name.rpartition(" ")
        free = {"allow_extra_args": True, "ignore_unknown_options": True} if verb.free_options else {}
        (groups[group] if group else app).command(word, context_settings=free)(make(verb))
