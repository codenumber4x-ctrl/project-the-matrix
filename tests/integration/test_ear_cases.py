"""The stored cases of the ear: shape, settings, mesh, and expected values of each part.

They are private and non-commercial, so no script downloads them. Make them with
`pixi run matrix-python examples/mesh_ear.py .anatomy/ear-cases 2`. Without them, this test shows as "Disabled".
"""

import hashlib
import os
from pathlib import Path

import pytest
import yaml

import matrix as mx
from matrix import _core

CASES = Path(os.environ["MATRIX_ANATOMY"]) / "ear-cases"
FILLED = ["tympanic-membrane-r", "malleus-r", "incus-r", "stapes-r", "cochlea-r", "vestibule-r", "auditory-tube-l",
          "inferior-colliculus-l", "medial-geniculate-body-l", "transverse-temporal-gyri-r"]  # fmt: skip


def case(name: str) -> dict:
    path = CASES / "settings" / f"{name}.yaml"
    assert path.is_file(), f"{path} is missing. Run: pixi run matrix-python examples/mesh_ear.py .anatomy/ear-cases 2"
    return yaml.safe_load(path.read_text(encoding="utf-8"))


def place(file: str) -> Path:
    return CASES / "settings" / file


def test_no_file_has_changed():
    for line in (CASES / "SHA256SUMS").read_text(encoding="utf-8").splitlines():
        expected, name = line.split("  ", 1)
        assert hashlib.sha256((CASES / name).read_bytes()).hexdigest() == expected, name


@pytest.mark.parametrize("name", FILLED)
def test_stored_mesh_gives_the_stored_values(name):
    stored = case(name)
    result = stored["result"]
    assert result["state"] == "meshed"
    found = mx.check(place(result["file"]))
    assert (found.elements, found.points) == (result["elements"], result["points"])
    assert found.closed
    assert found.volume_m3 * 1e6 == pytest.approx(result["volume_ml"], rel=1e-5)
    assert found.worst_shape == pytest.approx(result["worst_shape"], abs=6e-5)
    change = _core.measure_change(
        _core.read_surface(place(stored["part"]["file"]), stored["part"]["units"]),
        _core.surface_of(_core.read_mesh(place(result["file"]))),
    )
    assert change.volume_change == pytest.approx(result["volume_change"], rel=1e-4, abs=1e-8)
    assert change.largest_move_m * 1e3 == pytest.approx(result["largest_move_mm"], rel=1e-3)


def test_patches_of_skin_are_not_filled():
    assert case("helix-l")["result"] == {
        "grade": "open",
        "state": "open",
        "remarks": "A patch of skin without an inside",
    }
    assert not place("../meshes/helix-l.msh").exists()


def test_meshing_an_incus_again_stays_close_to_the_shape(tmp_path):
    """The mesher never gives the same mesh twice, so the limits are those of the grade "good"."""
    stored = case("incus-r")
    part, settings = stored["part"], stored["mesh"]
    made = mx.mesh(place(part["file"]), tmp_path / "again.msh", unit=part["units"], size=settings["size"],
                   max_change=settings["max_change"], limit=settings["time"])  # fmt: skip
    assert made.inverted == 0
    assert abs(made.volume_change) <= 0.01
    assert 0.7 < made.elements / stored["result"]["elements"] < 1.5
