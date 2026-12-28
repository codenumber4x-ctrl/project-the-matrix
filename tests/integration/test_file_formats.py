"""Other formats and repairs in Python, with no project."""

import matrix as mx
import numpy as np
import pytest
from conftest import body_part, fingerprint
from matrix import _core


@pytest.mark.parametrize("ending", ["msh", "vtu", "vtk", "inp", "bdf", "feb"])
def test_a_mesh_goes_to_each_format_and_back(femur_mesh, tmp_path, ending):
    report = mx.convert(femur_mesh.file, tmp_path / f"femur.{ending}", to_unit="mm")
    assert report.elements == femur_mesh.elements and report.unit == "mm" and not report.lost
    found = mx.check(tmp_path / f"femur.{ending}")
    assert found.kind == "mesh" and found.elements == femur_mesh.elements and not found.problems
    assert found.volume_m3 == pytest.approx(femur_mesh.volume_m3, rel=1e-9)
    assert np.allclose(_core.read_mesh(tmp_path / f"femur.{ending}").points, femur_mesh.mesh.points, atol=1e-10, rtol=0)


@pytest.mark.parametrize("ending", ["step", "iges", "brep"])
def test_a_bone_goes_to_cad_and_is_meshed_from_there(tmp_path, ending):
    tibia = body_part("FJ3387")
    report = mx.convert(tibia, tmp_path / f"tibia.{ending}", unit="mm")
    assert [p.code for p in report.lost] == ["E-EXPORT"]
    unit = "mm" if ending == "brep" else None  # the only one that does not say it
    assert mx.check(tmp_path / f"tibia.{ending}", unit=unit).volume_m3 == pytest.approx(mx.check(tibia, unit="mm").volume_m3)
    if ending == "step":  # part of TST-OPEN-102
        made = mx.mesh(tmp_path / "tibia.step", tmp_path / "tibia.msh", size="15 mm", max_change="1 mm")
        assert made.inverted == 0 and abs(made.volume_change) < 0.05
        assert not made.problems


def test_a_thin_part_that_lost_much_volume_is_refused(tmp_path):
    nerve = body_part("FJ1310")  # 0.03 cm3, and thinner than 1 mm
    with pytest.raises(mx.MatrixError) as wrong:
        mx.mesh(nerve, tmp_path / "nerve.msh", unit="mm", size="4 mm", max_change="0.3 mm")
    assert wrong.value.code == "E-MESH" and "less volume" in wrong.value.text
    assert not list(tmp_path.iterdir())


def test_repair_tells_every_change(femur, damaged, tmp_path):
    # Two missing triangles at different places, and one that is there twice.
    broken = damaged(femur, lambda triangles: triangles[1:900] + triangles[901:] + triangles[50:51])
    before = fingerprint(broken)
    report = mx.repair(broken, tmp_path / "good.ply", unit="mm")
    assert fingerprint(broken) == before
    assert sum("hole filled" in change for change in report.changes) == 2
    assert sum("double triangles" in change for change in report.changes) == 1
    assert report.after["closed"] and not report.problems and report.largest_move_m < 1e-9
    good = mx.check(tmp_path / "good.ply")
    assert good.closed and good.volume_m3 == pytest.approx(mx.check(femur, unit="mm").volume_m3, rel=1e-6)
    assert not mx.repair(tmp_path / "good.ply", tmp_path / "again.stl").changes


def test_wrong_wishes_are_named(femur, femur_mesh, tmp_path):
    for call, code in [
        (lambda: mx.convert(femur, tmp_path / "a.msh", unit="mm"), "E-EXPORT"),  # a skin has no elements
        (lambda: mx.convert(femur, tmp_path / "a.docx", unit="mm"), "E-EXPORT"),
        (lambda: mx.convert(femur, tmp_path / "a.stl"), "E-UNIT"),
        (lambda: mx.convert(femur_mesh.file, femur_mesh.file), "E-INPUT"),
        (lambda: mx.repair(femur, tmp_path / "a.stl", unit="mm", largest_hole="-1 mm"), "E-INPUT"),
        (lambda: mx.mesh(femur, tmp_path / "a.msh", unit="mm", mesher="other"), "E-INPUT"),
        (lambda: mx.mesh(femur, tmp_path / "a.msh", unit="mm", options={"epsr": 1}), "E-INPUT"),
    ]:
        with pytest.raises(mx.MatrixError) as error:
            call()
        assert error.value.code == code and error.value.fix
    assert not list(tmp_path.iterdir())
