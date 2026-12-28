"""The shapes of the ear, what the example scripts measure on them, and a first study of the eardrum.

Get them with packaging/anatomy/fetch_ear.sh. Without them, this test shows as "Disabled".
"""

import json
import os
import sys
from pathlib import Path

import numpy as np
import pytest

import matrix as mx

ROOT = Path(__file__).resolve().parents[2]
EAR = Path(os.environ["MATRIX_ANATOMY"]) / "ear"
sys.path.insert(0, str(ROOT / "examples"))

import measure_ear  # noqa: E402
import press_eardrum  # noqa: E402

# Volume in mm3 and open edges, from the platform's reader on 28 December 2026.
SHAPES = {"tympanic-membrane": (7.990, 0), "malleus": (15.33, 0), "incus": (18.76, 0), "stapes": (2.444, 0),
          "cochlea": (None, 52), "vestibule": (None, 64)}  # fmt: skip


@pytest.fixture(scope="module")
def parts() -> list[dict]:
    path = EAR / "parts.json"
    assert path.is_file(), f"{path} is missing. Run: bash packaging/anatomy/fetch_ear.sh"
    return json.loads(path.read_text(encoding="utf-8"))["parts"]


def test_every_part_has_two_sides_and_a_credit(parts):
    names = {part["id"] for part in parts}
    assert len(parts) == len(names) == 74
    assert all({f"{name[:-1]}l", f"{name[:-1]}r"} <= names for name in names)
    assert all((EAR / part["file"]).is_file() for part in parts)
    # The inner ear must never pass as a shape that may be sold or shared.
    for part in parts:
        assert ("NC" in part["credit"]) == (
            part["group"] in ("middle ear", "inner ear") or part["id"] == "cochlear-nerve-r"
        )


@pytest.mark.parametrize("side", ["l", "r"])
@pytest.mark.parametrize("name", SHAPES)
def test_shape_is_read_as_before(name, side):
    volume, open_edges = SHAPES[name]
    found = mx.check(EAR / f"{name}-{side}.stl", unit="m")
    assert found.closed == (open_edges == 0)
    if volume:
        assert found.volume_m3 * 1e9 == pytest.approx(volume, rel=1e-3)
    else:
        assert any(problem.text.startswith(f"{open_edges} open edges") for problem in found.problems)


def test_small_bones_have_human_sizes(parts):
    """The atlas is known to be too large in the stapes and the eardrum. See docs/references/ear-shapes.md."""
    marks = {name: np.array(place) * 1e3 for part in parts for name, place in part["marks"].items()}
    drum, umbo = measure_ear.eardrum(measure_ear.Part("tympanic-membrane", "right"))
    found = drum | measure_ear.small_bones("right", marks, umbo)
    for name in (
        "eardrum, mean thickness",
        "malleus, length",
        "malleus, volume",
        "incus, volume",
        "stapes, footplate length",
    ):
        _, low, high, _ = measure_ear.LIMITS[name]
        assert low <= found[name] <= high, name
    assert found["lever arms, malleus over incus"] == pytest.approx(1.25, rel=0.05)


def test_eardrum_gives_way_to_a_quiet_sound(tmp_path):
    """Coarse on purpose, so not near the measured movement. Checks the forces, the direction, and the material."""
    runs = press_eardrum.main(tmp_path / "press", "0.4", splits=0)["runs"]
    for run in runs.values():
        assert run["forces_do_not_balance_by"] < 1e-6
        assert run["swept_volume_mm3_per_kPa"] > 0
    for name in ("free", "handle"):  # four times as stiff, a quarter of the movement
        softer, stiffer = (runs[f"{name}-{word}"]["largest_nm_per_Pa"] for word in ("softer", "stiffer"))
        assert softer / stiffer == pytest.approx(4, rel=1e-3)
    assert runs["handle-softer"]["largest_nm_per_Pa"] < runs["free-softer"]["largest_nm_per_Pa"]
