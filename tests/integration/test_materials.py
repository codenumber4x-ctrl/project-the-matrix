"""A material is only good inside the range that its file states."""

import re

import matrix as mx
import numpy as np
import pytest


def strains(run) -> np.ndarray:
    """All three main strains of each element, from the squares of its edges before and after (Green, 1839)."""
    before = np.diff(run.mesh.points[run.mesh.tets], axis=1)
    after = np.diff((run.mesh.points + run.move_m)[run.mesh.tets], axis=1)
    change = np.linalg.solve(before, after)  # rows are edges, so this is the deformation gradient, transposed
    return np.sqrt(np.linalg.eigvalsh(change @ change.transpose(0, 2, 1))) - 1


def limited(example, name: str, strain: str):
    return example(name, ("material:\n", f"material:\n  valid_for: {{strain: {strain}}}\n"), ("steps: 5", "steps: 1"))


def test_a_material_outside_its_range(example, femur_mesh, tmp_path):
    """TST-MAT-101: a warning names the material, the value, and the place."""
    free = mx.run(limited(example, "femur-stance", "[-0.3, 0.6]"), tmp_path / "inside", mesh=femur_mesh.file)
    assert not any("its range is" in text for text in free.summary["warnings"])

    known = strains(free)
    low, high = known.min() / 2, known.max() / 2
    run = mx.run(limited(example, "femur-stance", f"[{low}, {high}]"), tmp_path / "outside", mesh=femur_mesh.file)
    told = [text for text in run.summary["warnings"] if "its range is" in text]
    print("\n".join(told))
    assert len(told) == 2  # one for pressing, one for pulling
    for text, value, element, outside in (
        (told[0], known.min(), known.min(axis=1).argmin(), (known.min(axis=1) < low).sum()),
        (told[1], known.max(), known.max(axis=1).argmax(), (known.max(axis=1) > high).sum()),
    ):
        assert f"{outside} of {len(known)} elements are outside" in text
        assert '"compact bone"' in text and f"its range is {low:g} to {high:g}" in text
        assert float(re.search(r"strain of (\S+)", text)[1]) == pytest.approx(value, rel=1e-2)
        assert f"element {element + 1}," in text
        place = [float(x) for x in re.search(r"at (\S+), (\S+), (\S+) mm", text).groups()]
        assert place == pytest.approx(1e3 * run.mesh.points[run.mesh.tets[element]].mean(axis=0), abs=0.06)


@pytest.mark.parametrize("strain", ["[0.1, 0.6]", "[0.3, -0.3]", "[-2, 1]", "[-0.3]", "[-0.3 mm, 1]"])
def test_a_range_that_makes_no_sense_is_refused(example, strain, tmp_path):
    problems = [p for p in mx.study.check(limited(example, "femur-stance", strain)) if p.level == "stop"]
    assert [p.field for p in problems] == ["material.valid_for.strain"]
