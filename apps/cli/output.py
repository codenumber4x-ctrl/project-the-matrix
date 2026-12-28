"""Prints text for people, or JSON for programs, and asks people."""

import dataclasses
import json
import math
import sys
from collections.abc import Iterator
from contextlib import contextmanager
from typing import Any

import typer

from matrix.errors import MatrixError


@contextmanager
def told(as_json: bool) -> Iterator[None]:
    """Turns an error into its text and exit code."""
    try:
        yield
    except MatrixError as error:
        print_error(error, as_json)
        raise typer.Exit(exit_code(error)) from None


def plain(value: Any) -> Any:
    if dataclasses.is_dataclass(value):
        return {f.name: plain(getattr(value, f.name)) for f in dataclasses.fields(value) if f.repr}
    if isinstance(value, list | tuple):
        return [plain(one) for one in value]
    if isinstance(value, dict):
        return {key: plain(one) for key, one in value.items()}
    if isinstance(value, float) and not math.isfinite(value):
        return None  # JSON has no word for it
    return value


def print_result(value: Any, as_json: bool, text: str) -> None:
    print(json.dumps(plain(value), indent=2, ensure_ascii=False, allow_nan=False) if as_json else text)


def print_error(error: MatrixError, as_json: bool) -> None:
    if as_json:
        print_result({"code": error.code, "text": error.text, "fix": error.fix, "problems": list(error.problems)}, True, "")
    else:
        print(error, file=sys.stderr)


def print_warnings(warnings: list) -> None:
    for one in warnings:
        say(f"Warning: {one}")


def has_value(one: Any) -> bool:
    return one not in (None, "", [], {})


def as_text(value: Any, indent: str = "") -> str:
    """Any answer of a command: one line for each value, and a table for a list of like things."""
    if isinstance(value, dict):
        return "\n".join(field_text(name, one, indent) for name, one in value.items() if has_value(one))
    if isinstance(value, list) and all(isinstance(one, dict) for one in value):
        return table_text(value, indent)
    if isinstance(value, list):
        return indent + ", ".join(map(plain_text, value))
    return indent + plain_text(value)


def field_text(name: str, value: Any, indent: str) -> str:
    title = indent + name
    is_short = not isinstance(value, dict | list) or (isinstance(value, list) and not isinstance(value[0], dict | list))
    if is_short and "\n" not in (text := as_text(value)):
        return f"{title}: {text}"
    return f"{title}:\n{as_text(value, indent + '  ')}"


def table_text(rows: list[dict], indent: str) -> str:
    """Columns that are empty everywhere are left out. Things too large for one line stand below each other."""
    if any(isinstance(one, dict) and len(one) > 3 for row in rows for one in row.values()):
        return "\n\n".join(as_text(row, indent) for row in rows)
    names = [name for name in dict.fromkeys(name for row in rows for name in row) if any(has_value(row.get(name)) for row in rows)]
    lines = [names] + [[plain_text(row.get(name)) for name in names] for row in rows]
    widths = [min(40, max(len(line[i]) for line in lines)) for i in range(len(names))]
    return "\n".join((indent + "  ".join(map(str.ljust, line, widths))).rstrip() for line in lines)


def plain_text(value: Any) -> str:
    if value is None:
        return ""
    if isinstance(value, bool):
        return "yes" if value else "no"
    if isinstance(value, float):
        return f"{value:.6g}"
    if isinstance(value, dict):
        return ", ".join(f"{name}={plain_text(one)}" for name, one in value.items())
    if isinstance(value, list):
        return ", ".join(map(plain_text, value))
    return str(value)


def say(text: str) -> None:
    """Progress. Not part of the result, so it goes to the error stream."""
    print(text, file=sys.stderr, flush=True)


def exit_code(error: MatrixError) -> int:
    return error.exit_code


def is_person() -> bool:
    return sys.stdin.isatty()


def ask(question: str, yes: bool) -> None:
    """E-DECLINED unless the answer is yes. A script says it with --yes."""
    if yes or (is_person() and typer.confirm(question, err=True)):
        return
    raise MatrixError("E-DECLINED", f"{question} Nobody said yes", "Nothing was changed. In a script, add --yes")


def ask_text(question: str) -> str:
    return typer.prompt(question, err=True)


def ask_unit(unit: str | None, file: str, as_json: bool) -> str | None:
    """Shape files hold no unit. A person is asked, a script must say it."""
    needs_one = not file.lower().endswith(".msh")
    if unit is None and needs_one and not as_json and is_person():
        return typer.prompt(f"Unit of {file} (mm, cm, m, or inch)")
    return unit
