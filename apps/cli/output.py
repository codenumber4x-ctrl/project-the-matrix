"""Prints text for people, or JSON for programs."""

import dataclasses
import json
import math
import sys
from typing import Any

import typer

from matrix.errors import MatrixError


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


def say(text: str) -> None:
    """Progress. Not part of the result, so it goes to the error stream."""
    print(text, file=sys.stderr, flush=True)


def exit_code(error: MatrixError) -> int:
    return error.exit_code


def ask_unit(unit: str | None, file: str, as_json: bool) -> str | None:
    """Shape files hold no unit. A person is asked, a script must say it."""
    needs_one = not file.lower().endswith(".msh")
    if unit is None and needs_one and not as_json and sys.stdin.isatty():
        return typer.prompt(f"Unit of {file} (mm, cm, m, or inch)")
    return unit
