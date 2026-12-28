"""One step on one file, with no project and no study."""

import re
import signal
import time

import matrix as mx
import numpy as np
import pytest
from conftest import body_part, fingerprint
from matrix import _core


def stated(path) -> tuple[list[float], float]:
    """Bounds (mm) and volume (cm3), as the makers of the shape wrote them in the file."""
    text = path.read_text()
    bounds = re.search(r"Bounds\(mm\): (.+)", text)[1]
    return [float(x) for x in re.findall(r"-?\d+\.\d+", bounds)], float(re.search(r"Volume\(cm3\): (\S+)", text)[1])


def test_check_agrees_with_the_makers_of_the_shape(biceps):
    report = mx.check(biceps, unit="mm")
    bounds, volume = stated(biceps)
    assert report.kind == "surface" and report.closed and not report.problems
    assert 1e6 * report.volume_m3 == pytest.approx(volume, rel=1e-4)
    # The makers' box is up to 0.5 mm away from their own points for some muscles.
    assert 1e3 * np.array([report.low_m, report.high_m]).ravel() == pytest.approx(bounds, abs=0.5)


def test_mesh_one_file_and_check_it_again(femur, tmp_path):
    before = fingerprint(femur)
    target = tmp_path / "femur.msh"
    quality = mx.mesh(femur, target, unit="mm", size="10 mm", max_change="0.8 mm")
    assert fingerprint(femur) == before
    assert quality.inverted == 0 and not quality.problems
    shape = mx.check(femur, unit="mm")
    assert abs(quality.volume_change) < 0.02
    assert quality.volume_m3 == pytest.approx(shape.volume_m3 * (1 + quality.volume_change))

    report = mx.check(target)  # our own files state their unit
    assert report.kind == "mesh" and not report.problems
    assert report.elements == quality.elements
    assert report.volume_m3 == quality.volume_m3
    again = _core.read_mesh(target)
    assert np.array_equal(again.points, quality.mesh.points) and np.array_equal(again.tets, quality.mesh.tets)


def test_size_is_chosen_from_the_shape_when_not_given(biceps, tmp_path):
    report = mx.check(biceps, unit="mm")
    diagonal = np.linalg.norm(np.subtract(report.high_m, report.low_m))
    quality = mx.mesh(biceps, tmp_path / "biceps.vtu", unit="mm")
    assert quality.size_m == pytest.approx(diagonal / 20)
    assert quality.max_change_m == pytest.approx(diagonal / 1000)
    head = (tmp_path / "biceps.vtu").read_bytes()[:1000].decode("ascii", "replace")
    assert f'NumberOfPoints="{quality.points}" NumberOfCells="{quality.elements}"' in head


def test_a_mesh_from_another_program_needs_its_unit(femur_mesh, tmp_path):
    text = open(femur_mesh.file).read()
    other = tmp_path / "other.msh"
    other.write_text(re.sub(r"\$Comments.*\$EndComments\n", "", text, flags=re.S))
    with pytest.raises(mx.MatrixError) as error:
        mx.check(other)
    assert error.value.code == "E-UNIT"
    assert mx.check(other, unit="mm").volume_m3 == pytest.approx(1e-9 * femur_mesh.volume_m3)
    with pytest.raises(mx.MatrixError) as error:  # it says metres itself
        mx.check(femur_mesh.file, unit="mm")
    assert error.value.code == "E-UNIT"


def test_a_shape_with_a_missing_triangle(femur, tmp_path):
    lines = femur.read_text().splitlines(keepends=True)
    first = next(i for i, line in enumerate(lines) if line.startswith("f "))
    broken = tmp_path / "broken.obj"
    broken.write_text("".join(lines[:first] + lines[first + 1 :]))
    report = mx.check(broken, unit="mm")
    assert not report.closed
    assert [p.code for p in report.problems] == ["E-SHAPE"]
    assert report.problems[0].text.startswith("3 open edges")


@pytest.mark.parametrize(
    ("target", "unit", "size", "code"),
    [
        ("femur.msh", None, "20 mm", "E-UNIT"),
        ("femur.msh", "kg", "20 mm", "E-UNIT"),
        ("femur.msh", "mm", "20", "E-UNIT"),
        ("femur.msh", "mm", "20 N", "E-UNIT"),
        ("femur.msh", "mm", "-20 mm", "E-INPUT"),
        ("femur.msh", "mm", "0 mm", "E-INPUT"),
        ("femur.step", "mm", "20 mm", "E-EXPORT"),
        ("missing/femur.msh", "mm", "20 mm", "E-INPUT"),
    ],
)
def test_wrong_values_for_a_mesh_are_named(femur, tmp_path, target, unit, size, code):
    with pytest.raises(mx.MatrixError) as error:
        mx.mesh(femur, tmp_path / target, unit=unit, size=size)
    assert error.value.code == code
    assert error.value.text and error.value.fix
    assert not list(tmp_path.iterdir())


@pytest.mark.parametrize("wish", [{"max_change": "0 mm"}, {"limit": "0 s"}, {"limit": "-1 min"}, {"cores": 0}])
def test_wishes_that_make_no_sense_are_refused(femur, tmp_path, wish):
    with pytest.raises(mx.MatrixError) as error:
        mx.mesh(femur, tmp_path / "femur.msh", unit="mm", **wish)
    assert error.value.code == "E-INPUT"


def test_more_cores_than_there_are_and_a_very_long_limit(femur, tmp_path):
    assert mx.mesh(femur, tmp_path / "femur.msh", unit="mm", size="20 mm", max_change="2 mm", cores=10**20, limit="1e300 s").elements


def test_a_limit_of_part_of_a_second(femur, tmp_path):
    with pytest.raises(mx.MatrixError) as error:
        mx.mesh(femur, tmp_path / "femur.msh", unit="mm", size="2 mm", limit="0.5 s")
    assert error.value.code == "E-TOOL"
    seconds = float(re.search(r"after ([\d.]+) s", error.value.text)[1])
    assert 0 < seconds <= 0.5


def half(triangles):
    return triangles[: len(triangles) // 2]


def turned_over(triangles):
    return ["f " + " ".join(reversed(line.split()[1:])) for line in triangles]


@pytest.mark.parametrize(("change", "word"), [(half, "open edges"), (turned_over, "inside out")])
def test_a_faulty_shape_is_meshed_with_a_warning(femur, damaged, command, tmp_path, change, word):
    shape = damaged(femur, change)
    quality = mx.mesh(shape, tmp_path / "x.msh", unit="mm", size="20 mm", max_change="2 mm")
    assert any(word in p.text and p.level == "warn" for p in quality.problems)
    if change is half:
        assert any("skin moved" in p.text for p in quality.problems)
    else:
        assert abs(quality.volume_change) < 0.2  # wide elements, but no change of sign
    told = command("mesh", shape, "-o", "y.msh", "--units", "mm", "--size", "20 mm", "--max-change", "2 mm")
    assert told.code == 0 and "Warning" in told.out and word in told.out


class Stopped(Exception):
    pass


@pytest.mark.parametrize("after_s", [0.01, 0.05, 0.15, 0.3])
def test_a_signal_stops_the_mesher_whenever_it_comes(tmp_path, after_s):
    """Also while the shape is still being read, before the mesher was started."""
    shape = body_part("FJ2810")  # 203,382 triangles

    def stop(number, frame):
        raise Stopped

    old = signal.signal(signal.SIGALRM, stop)
    start = time.monotonic()
    try:
        signal.setitimer(signal.ITIMER_REAL, after_s)
        with pytest.raises(Stopped):
            mx.mesh(shape, tmp_path / "x.msh", unit="mm", limit="40 s")
    finally:
        signal.setitimer(signal.ITIMER_REAL, 0)
        signal.signal(signal.SIGALRM, old)
    assert time.monotonic() - start < 10


def test_a_mesh_never_replaces_its_shape(femur, tmp_path):
    copy = tmp_path / "copy.msh"  # any ending, to get past the check of the format
    copy.write_bytes(femur.read_bytes())
    with pytest.raises(mx.MatrixError) as error:
        mx.mesh(copy, copy, unit="mm")
    assert error.value.code == "E-INPUT"
    assert fingerprint(copy) == fingerprint(femur)


def test_arrays_are_safe_after_their_owner_is_gone(femur):
    points = _core.read_surface(femur, "mm").points  # the surface itself is dropped at once
    assert not points.flags.writeable
    assert np.isfinite(points).all() and len(points) == mx.check(femur, unit="mm").points
