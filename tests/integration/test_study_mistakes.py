"""Mistakes in a study file are all found at once, each with its line and field."""

import time

import matrix as mx
import pytest
from matrix import study

SIZE, LOAD = "  size: 6 mm", "where: hip, value: [0 N, 0 N, -684 N]"

# what is replaced, by what, and then: field, code, and a word of the message
PLANTED = [
    (SIZE, "  szie: 6 mm", "mesh.szie", "E-CONFIG", 'Did you mean "size"'),
    (SIZE, "  size: 6", "mesh.size", "E-UNIT", "unit"),
    (SIZE, "  size: 6 N", "mesh.size", "E-UNIT", "N"),
    (SIZE, "  size: [6 mm]", "mesh.size", "E-CONFIG", "a list"),
    (SIZE, "  size:", "mesh.size", "E-CONFIG", "empty"),
    (SIZE, "  size: -6 mm", "mesh.size", "E-CONFIG", "not possible"),
    (SIZE, "  size: 6 mm\n  size: 7 mm", "mesh.size", "E-CONFIG", "twice"),
    ("  units: mm", "  units: parsec", "part.units", "E-CONFIG", "parsec"),
    ("  units: mm\n", "", "part.units", "E-CONFIG", "missing"),
    ("FJ3365.obj", "FJ0000.obj", "part.file", "E-NOTFOUND", "fetch_bodyparts3d.sh"),
    ("hip: {along: [0.96, 1]}", "hip: {along: [1, 0.96]}", "regions.hip.along", "E-CONFIG", "piece"),
    ("hip: {along: [0.96, 1]}", "hip: {along: [0.96]}", "regions.hip.along", "E-CONFIG", "1 values, not 2"),
    ("model: neo-Hookean", "model: rubber", "material.mechanical.model", "E-CONFIG", "neo-Hookean"),
    ("        value: 0.3\n", "        value: 0.5\n",
     "material.mechanical.parameters.poisson_ratio.value", "E-CONFIG", "not possible"),
    ("        source: Assumed. Common in models of bone, not measured here\n", "",
     "material.mechanical.parameters.poisson_ratio.source", "E-CONFIG", "missing"),
    (LOAD, "where: hop, value: [0 N, 0 N, -684 N]", "steps[1].conditions[2].where", "E-NOTFOUND", "knee, hip"),
    (LOAD, "where: hip, value: [0 N, 0 N, -684 kPa]", "steps[1].conditions[2].value", "E-UNIT", "kPa"),
    (LOAD, "where: hip, value: 684 N", "steps[1].conditions[2].value", "E-CONFIG", "not a list"),
    ("kind: hold", "kind: glue", "steps[1].conditions[1].kind", "E-CONFIG", "hold or move"),
    ("solver: febio", "solver: other", "steps[1].solver", "E-CONFIG", "febio"),
    ("steps: 5", "steps: many", "steps[1].settings.steps", "E-CONFIG", "whole number"),
    ("steps: 5", "steps: \u00b2", "steps[1].settings.steps", "E-CONFIG", "whole number"),
    ("steps: 5", "steps: " + 5000 * "9", "steps[1].settings.steps", "E-CONFIG", "whole number"),
    ("cores: 2", "cores: 99999999999999999999", "resources.cores", "E-CONFIG", "whole number"),
    ("$MATRIX_ANATOMY/bodyparts3d/obj/FJ3365.obj", 5000 * "a", "part.file", "E-NOTFOUND", "no file"),
    ("$MATRIX_ANATOMY/bodyparts3d/obj/FJ3365.obj", "~nobodyxx/a", "part.file", "E-NOTFOUND", "no file"),
    ("physics: [structure]", "physics: [[structure]]", "steps[1].physics", "E-CONFIG", "structure"),
    ("format: 1", "format: 2", "format", "E-VERSION", "newer"),
]  # fmt: skip


def line_of(path, text: str) -> int:
    return path.read_text("utf-8").split(text)[0].count("\n") + 1


@pytest.mark.parametrize(("old", "new", "field", "code", "word"), PLANTED)
def test_each_mistake_has_its_line_and_field(example, old, new, field, code, word):
    """Part of TST-CORE-107: study files. Project and material files do not exist yet."""
    path = example("femur-stance", (old, new))
    found = [p for p in study.check(path) if p.level == "stop"]
    assert [(p.field, p.code) for p in found] == [(field, code)]
    problem = found[0]
    assert word in f"{problem.text} {problem.fix}"
    if new.strip() and "missing" not in word:
        # Where a field is there twice, the second is named.
        assert problem.line == line_of(path, new) + new.rstrip("\n").count("\n")


def test_all_mistakes_are_found_at_once(example):
    """Part of TST-CORE-107: a wrong name, type, unit, and link in one file."""
    path = example(
        "femur-stance",
        ("max_change", "max_chnage"), (SIZE, "  size: [6 mm]"), ("19.9 GPa", "19.9 mm"), ("where: hip", "where: hop"),
    )  # fmt: skip
    found = {(p.line, p.field) for p in study.check(path)}
    assert found == {
        (line_of(path, "max_chnage"), "mesh.max_chnage"),
        (line_of(path, "size: ["), "mesh.size"),
        (line_of(path, "19.9 mm"), "material.mechanical.parameters.youngs_modulus.value"),
        (line_of(path, "where: hop"), "steps[1].conditions[2].where"),
    }
    with pytest.raises(mx.MatrixError) as error:
        mx.run(path, path.parent / "out")
    assert error.value.code == "E-CHECK" and len(error.value.problems) == 4
    assert not (path.parent / "out").exists()


def test_broken_yaml_names_its_line(example):
    path = example("femur-stance", ("regions:\n", "regions: {\n"))
    (problem,) = [p for p in study.check(path) if p.level == "stop"]
    assert problem.code == "E-CONFIG" and problem.line >= line_of(path, "regions: {")


def test_deep_blocks_give_an_answer(example):
    path = example("femur-stance", ("regions:\n", "regions: " + 3000 * "[" + 3000 * "]" + "\nothers:\n"))
    (problem,) = [p for p in study.check(path) if p.level == "stop"]
    assert problem.code == "E-CONFIG"


def test_names_that_grow_when_written_out_do_not_hang(example):
    """Each line holds the one before it ten times, so written out this is 10^9 words."""
    lines = ["x0: &x0 [lol, lol]"] + [f"x{i}: &x{i} [{', '.join(10 * [f'*x{i - 1}'])}]" for i in range(1, 10)]
    path = example(
        "femur-stance", ("format: 1\n", "\n".join(["format: 1", *lines, "? *x9", ": 1", ""])),
        ("model: neo-Hookean", "model: [*x9]"),
    )  # fmt: skip
    start = time.monotonic()
    fields = {p.field for p in study.check(path)}
    assert time.monotonic() - start < 10
    assert "material.mechanical.model" in fields


def test_a_second_activation_is_refused(example):
    line = "      - {kind: activation, value: 1}\n"
    path = example("biceps-contraction", (line, line + line.replace("1}", "0}")))
    (problem,) = [p for p in study.check(path) if p.level == "stop"]
    assert "two activations" in problem.text and problem.line == line_of(path, "value: 0}")


def test_more_cores_than_this_computer_has_give_a_warning(example):
    (problem,) = study.check(example("femur-stance", ("cores: 2", "cores: 5000")))
    assert problem.level == "warn" and problem.field == "resources.cores"


def test_a_study_in_which_nothing_happens_gives_a_warning(example):
    line = "      - {kind: activation, value: 1}\n"
    for name, change in (
        ("femur-stance", ("-684 N", "0 N")), ("biceps-contraction", (line, "")),
        ("biceps-contraction", (line, line.replace("1}", "0}"))),
    ):  # fmt: skip
        (problem,) = study.check(example(name, change))
        assert problem.level == "warn" and problem.field == "steps[1].conditions"


def test_faults_of_the_shape_are_shown(example, damaged, femur, command):
    shape = damaged(femur, lambda triangles: triangles[: 3 * len(triangles) // 4])
    path = example("femur-stance", ("$MATRIX_ANATOMY/bodyparts3d/obj/FJ3365.obj", str(shape)))
    (problem,) = study.check(path)
    assert problem.level == "warn" and problem.code == "E-SHAPE" and "open edges" in problem.text
    told = command("check", path)
    assert told.code == 0 and "Warning" in told.out and "open edges" in told.out
    shape.write_text(shape.read_text() + "f 1 2 999999\n")
    (problem,) = study.check(path)
    assert problem.level == "stop" and problem.code == "E-READ" and problem.field == "part.file"


def test_a_ratio_near_one_half_gives_a_warning(example):
    path = example("biceps-contraction", ("value: 0.45\n        source: Chosen", "value: 0.49\n        source: Chosen"))
    (problem,) = study.check(path)
    assert problem.level == "warn" and problem.field == "material.mechanical.parameters.poisson_ratio"


def test_regions_that_touch_cannot_both_be_held(example):
    path = example("biceps-contraction", ("along: [0.72, 1]", "along: [0.2, 1]"))
    (problem,) = study.check(path)
    assert "share points" in problem.text


def test_the_examples_have_no_mistakes(example):
    for name in ("femur-stance", "biceps-contraction"):
        assert study.check(example(name)) == []
