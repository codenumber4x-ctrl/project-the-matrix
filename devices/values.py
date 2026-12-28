"""Reads the numbers of a model from its settings file, where each one stands with its unit and its source."""

import dataclasses
import math

from matrix.errors import MatrixError


def unit(name: str):
    """A field of a model, in this unit: `mass: float = unit("kg")`."""
    return dataclasses.field(metadata={"unit": name})


def read_values(model: type, values: dict, sources: dict, place: str):
    """Makes `model` from entries like `mass: [7.30e-6, kg, heslinga]`: number or list, unit, name of the source.

    A unit is compared, not converted, so a wrong one stops the run.
    """

    def stop(field: str, text: str, fix: str):
        raise MatrixError("E-CONFIG", f"{place}.{field}: {text}", fix)

    fields = {field.name: field.metadata["unit"] for field in dataclasses.fields(model)}
    if not isinstance(values, dict):
        stop("values", "There are no values", f"Give {', '.join(fields)}")
    for name in values:
        if name not in fields:
            stop(name, "This value is unknown", f"The model has {', '.join(fields)}")
    read = {}
    for name, expected in fields.items():
        entry = values.get(name)
        if not (isinstance(entry, list) and len(entry) == 3):
            stop(name, "The value is missing or incomplete", f"Write [number, {expected}, source]")
        number, given, source = entry
        if str(given) != expected:
            stop(name, f"The unit is {given}", f"Convert the value to {expected}")
        if source not in sources:
            stop(name, f"The source {source} is not in the list", "Add it under sources")
        numbers = number if isinstance(number, list) else [number]
        flat = [x for row in numbers for x in (row if isinstance(row, list) else [row])]
        if not flat or not all(isinstance(x, (int, float)) and math.isfinite(x) for x in flat):
            stop(name, "This is not a number", "YAML needs a point and a sign in 1.0e-6")
        read[name] = number
    return model(**read)
