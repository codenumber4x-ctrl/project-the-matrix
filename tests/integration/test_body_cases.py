"""The stored cases of the whole body: shape, settings, mesh, and expected values of each part.

Get them with packaging/anatomy/fetch_body_cases.sh. The first tests take a few parts. With
MATRIX_ALL_CASES=1, every part is read.
"""

import os
from pathlib import Path

import pytest
import yaml

import matrix as mx
from matrix import _core


@pytest.fixture
def own_settings(tmp_path, monkeypatch):
    for name in ("CONFIG", "STATE"):
        monkeypatch.setenv(f"XDG_{name}_HOME", str(tmp_path / name.lower()))


CASES = Path(os.environ["MATRIX_ANATOMY"]) / "body-cases"
SOME = ["femur-r", "humerus-l", "first-rib-r", "nasal-bone-l", "patella-r", "long-head-of-biceps-brachii-r",
        "gracilis-muscle-r", "sartorius-muscle-l", "soleus-muscle-r", "crural-fascia-l"]  # fmt: skip
AGAIN = ["nasal-bone-l", "patella-r", "long-head-of-biceps-brachii-r"]


def names() -> list[str]:
    if os.environ.get("MATRIX_ALL_CASES") != "1":
        return SOME
    return sorted(path.stem for path in (CASES / "settings").glob("*.yaml"))


def case(name: str) -> dict:
    path = CASES / "settings" / f"{name}.yaml"
    assert path.is_file(), f"{path} is missing. Run: bash packaging/anatomy/fetch_body_cases.sh"
    return yaml.safe_load(path.read_text(encoding="utf-8"))


def place(file: str) -> Path:
    return CASES / "settings" / file


@pytest.mark.parametrize("name", names())
def test_stored_mesh_gives_the_stored_values(name):
    stored = case(name)
    part, result = stored["part"], stored["result"]
    skin = mx.check(place(part["file"]), unit=part["units"])
    assert skin.triangles >= 50
    if result["state"] != "meshed":
        assert not place(f"../meshes/{name}.msh").exists()
        return
    found = mx.check(place(result["file"]))
    assert (found.elements, found.points) == (result["elements"], result["points"])
    assert found.volume_m3 * 1e6 == pytest.approx(result["volume_ml"], rel=1e-5)
    assert found.worst_shape == pytest.approx(result["worst_shape"], abs=6e-5)
    change = _core.measure_change(
        _core.read_surface(place(part["file"]), part["units"]), _core.surface_of(_core.read_mesh(place(result["file"])))
    )
    assert change.volume_change == pytest.approx(result["volume_change"], rel=1e-4, abs=1e-8)
    assert change.largest_move_m * 1e3 == pytest.approx(result["largest_move_mm"], rel=1e-3)


@pytest.mark.parametrize("name", AGAIN)
def test_meshing_again_stays_close_to_the_shape(name, tmp_path):
    """The mesher never gives the same mesh twice, so the limits are those of the grade "good"."""
    stored = case(name)
    part, settings = stored["part"], stored["mesh"]
    assert stored["result"]["grade"] == "good"
    made = mx.mesh(place(part["file"]), tmp_path / "again.msh", unit=part["units"], size=settings["size"],
                   max_change=settings["max_change"], limit=settings["time"])  # fmt: skip
    assert made.inverted == 0
    assert abs(made.volume_change) <= 0.01
    assert made.largest_move_m <= 1e-3
    # In 13 tries the right settings gave 0.79 to 1.14 times the stored number. Twice the size gave 0.66 or
    # less, and half the size 2.4 or more.
    assert 0.7 < made.elements / stored["result"]["elements"] < 1.5


LOST = ["popliteal-fascia-r", "longus-colli-muscle-l", "tendon-of-extensor-digitorum-longus-l"]


@pytest.mark.parametrize("name", LOST)
def test_a_mesh_that_lost_the_part_is_refused(name, tmp_path, own_settings):
    """Part of TST-MESH-131. Of the first, a thin sheet with holes, the mesher leaves one element, or loose pieces. All the stored ones of
    this kind take many minutes, so these are three of 19."""
    stored = case(name)
    part, settings = stored["part"], stored["mesh"]
    assert abs(stored["result"]["volume_change"]) > 0.3
    sizes = {"size": settings["size"], "max_change": settings["max_change"], "limit": settings["time"]}
    with pytest.raises(mx.MatrixError) as alone:
        mx.mesh(place(part["file"]), tmp_path / "sheet.msh", unit=part["units"], **sizes)
    assert alone.value.code == "E-MESH" and alone.value.fix
    assert not (tmp_path / "sheet.msh").exists()

    with mx.new(tmp_path / "leg") as leg:
        sheet = leg.import_file(place(part["file"]), units=part["units"])[0]
        with pytest.raises(mx.MatrixError) as inside:
            sheet.mesh(**sizes)
        assert inside.value.code == "E-MESH"
        assert len(leg.meshes) == 0 and not list(leg.folder.glob("cache/meshes/*"))
