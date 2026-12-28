"""What a study says must be what is solved, and a run must say when its result cannot be trusted."""

import json
import re
import time

import matrix as mx
import numpy as np
import pytest
from conftest import body_part
from matrix import _core, study

ACTIVE = "      - {kind: activation, value: 1}\n"


@pytest.fixture(scope="module")
def biceps_mesh(tmp_path_factory):
    path = tmp_path_factory.mktemp("mesh") / "biceps.msh"
    return mx.mesh(body_part("FJ1478"), path, unit="mm", size="12 mm", max_change="1 mm")


def number(text: str, name: str) -> float:
    return float(re.search(rf"<{name}[^>]*>([^<]+)</{name}>", text)[1])


def test_every_value_of_a_study_reaches_the_solver(example, biceps_mesh, tmp_path):
    path = example(
        "biceps-contraction",
        ("1055.8 kg/m^3", "1.1 g/cm^3"), ("500 kPa", "0.7 MPa"), ("value: 0.45\n        source: Chosen", "value: 0.4\n        source: Chosen"),
        ("171 kPa", "123 kPa"), ("value: 0.45\n        source: https", "value: 0.3\n        source: https"),
        (ACTIVE, ACTIVE.replace("1}", "0.5}") + "      - {kind: load, where: belly, value: [0.1 N, 0.2 N, -30 mN]}\n"),
        ("{kind: hold, where: high_tendon}", "{kind: move, where: high_tendon, value: [1 mm, -0.2 cm, 3e-3 m]}"),
        ("  high_tendon: {along", "  belly: {along: [0.4, 0.6]}\n  high_tendon: {along"), ("steps: 10", "steps: 7"),
    )  # fmt: skip
    run = mx.run(path, tmp_path / "out", mesh=biceps_mesh.file)
    model = (run.folder / "model.feb").read_text()
    assert number(model, "E") == pytest.approx(0.7e6)
    assert number(model, "v") == 0.4
    assert number(model, "density") == pytest.approx(1100)
    assert number(model, "smax") == pytest.approx(123e3)
    assert number(model, "activation") == 0.5
    assert "exp(-((x-1)^2)/0.3)" in model
    assert number(model, "time_steps") == 7

    points = run.mesh.points
    axis = _core.long_axis(_core.read_surface(body_part("FJ1478"), "mm").points)
    height = points @ np.array(axis)
    share = (height - height.min()) / np.ptp(height)
    assert np.allclose(run.move_m[share >= 0.72], [1e-3, -2e-3, 3e-3], atol=1e-12)
    assert np.allclose(run.move_m[share <= 0.25], 0, atol=1e-12)
    belly = np.count_nonzero((share >= 0.4) & (share <= 0.6))
    each = np.fromstring(re.search(r"<nodal_load.*?<value lc=\"1\">([^<]+)<", model, re.S)[1], sep=",")
    assert each * belly == pytest.approx([0.1, 0.2, -0.03])
    assert run.reaction_N.sum(axis=0) == pytest.approx([-0.1, -0.2, 0.03], abs=1e-6)
    between = (share[run.mesh.tets] > 0.25).any(axis=1) & (share[run.mesh.tets] < 0.72).any(axis=1)
    assert (run.fibres[between] @ np.array(axis)).mean() > 0.9  # from the low to the high tendon


def test_a_large_change_of_volume_gives_a_warning(example, biceps_mesh, tmp_path):
    """The muscle is pressed to 4/5 of its length, and its sides are held at the ends only."""
    path = example(
        "biceps-contraction", (ACTIVE, ""), ("{kind: hold, where: high_tendon}", "{kind: move, where: high_tendon, value: [0 m, 0 m, -35 mm]}"),
        ("value: 0.45\n        source: Chosen", "value: 0.1\n        source: Chosen"),
    )  # fmt: skip
    run = mx.run(path, tmp_path / "out", mesh=biceps_mesh.file)
    share = run.summary["results"]["share_of_volume_changed_by_over_10_percent"]
    volumes = _core.volumes_of(run.mesh)
    assert share == pytest.approx(volumes[abs(run.volume_ratio - 1) > 0.1].sum() / volumes.sum())
    assert share > 0 and any("by more than a tenth" in warning for warning in run.summary["warnings"])


def test_a_resting_muscle_and_an_unloaded_bone_stay_still(example, biceps_mesh, femur_mesh, tmp_path):
    for name, change, mesh in (
        ("biceps-contraction", (ACTIVE, ACTIVE.replace("1}", "0}")), biceps_mesh), ("biceps-contraction", (ACTIVE, ""), biceps_mesh),
        ("femur-stance", ("-684 N", "0 N"), femur_mesh),
    ):  # fmt: skip
        run = mx.run(example(name, change), tmp_path / f"out{len(list(tmp_path.iterdir()))}", mesh=mesh.file)
        assert np.abs(run.move_m).max() < 1e-12
        assert run.summary["balance"]["passed"] and run.summary["balance"]["force_left_over"] is None
        assert any("No force acts" in warning for warning in run.summary["warnings"])


def test_a_small_load_is_solved_and_balanced(example, femur_mesh, tmp_path):
    run = mx.run(example("femur-stance", ("-684 N", "-1 N")), tmp_path / "out", mesh=femur_mesh.file)
    assert run.summary["results"]["force_on_held_regions_N"]["knee"] == pytest.approx([0, 0, 1], abs=1e-5)
    assert run.summary["balance"]["passed"] and run.summary["balance"]["rounding_N"] < 1e-4


@pytest.mark.parametrize("finished_mesh", [False, True])
def test_a_run_on_a_faulty_shape_says_so(example, damaged, femur, femur_mesh, tmp_path, finished_mesh):
    # A quarter is gone. For the finished mesh one triangle is, because that mesh must still fit the shape.
    shape = damaged(femur, lambda triangles: triangles[1:] if finished_mesh else triangles[: 3 * len(triangles) // 4])
    path = example(
        "femur-stance", ("$MATRIX_ANATOMY/bodyparts3d/obj/FJ3365.obj", f"shapes/{shape.name}"), ("size: 6 mm", "size: 20 mm"), ("max_change: 0.5 mm", "max_change: 2 mm"),
    )  # fmt: skip
    mesh = femur_mesh.file if finished_mesh else None
    with pytest.raises(mx.MatrixError) as error:  # decision 0025: a shape with holes stops a run
        mx.run(path, tmp_path / "out", mesh=mesh)
    assert error.value.code == "E-SHAPE" and "holes" in error.value.text and not (tmp_path / "out").exists()
    run = mx.run(path, tmp_path / "out", mesh=mesh, allow_holes=True)
    assert any("open edges" in warning for warning in run.summary["warnings"])
    assert "mesh.allow_holes" in (run.folder / "settings.yaml").read_text()
    assert f"shapes/{shape.name}" in run.summary["inputs_sha256"]


def test_the_mesher_and_the_solver_share_one_time_limit(example, femur_mesh, stand_in, tmp_path, monkeypatch):
    """The stand-ins hand back a finished mesh after 2 s, and then solve for ever."""
    stand_in("ftetwild", "FloatTetwild_bin", f"sleep 2; cp '{femur_mesh.file}' out.msh")
    monkeypatch.setenv("MATRIX_TOOLS", str(stand_in("febio", "febio4", "sleep 300")))
    start = time.monotonic()
    with pytest.raises(mx.MatrixError) as error:
        mx.run(example("femur-stance", ("time: 20 min", "time: 4 s")), tmp_path / "out")
    assert 3.5 < time.monotonic() - start < 6
    assert error.value.code == "E-TOOL" and "febio4" in error.value.text
    assert json.loads((tmp_path / "out/error.json").read_text())["code"] == "E-TOOL"


RAW = "    raw:\n      Control: {time_steps: 4, step_size: 0.25}\n      Loads: {body_load: {type: body force, force: {lc: 1, value: [0, 0, 9.81]}}}\n"


def test_a_study_may_use_the_words_of_the_solver(example, femur_mesh, tmp_path):
    """The bone carries its own weight, which our own words cannot say yet."""
    path = example("femur-stance", ("-684 N", "0 N"), ("    settings: {steps: 5}\n", "    settings: {steps: 5}\n" + RAW))
    assert all(one.level == "warn" for one in study.check(path))
    run = mx.run(path, tmp_path / "out", mesh=femur_mesh.file)
    model = (run.folder / "model.feb").read_text()
    assert number(model, "time_steps") == 4 and "body force" in model
    weight = _core.volumes_of(run.mesh).sum() * 1900 * 9.81
    # FEBio subtracts a body force, so a positive one pulls down here, and the knee pushes up.
    assert run.reaction_N.sum(axis=0) == pytest.approx([0, 0, weight], abs=1e-6 * weight)
    assert run.summary["balance"]["passed"] is None
    assert any("was not judged" in warning for warning in run.summary["warnings"])


def test_wrong_words_of_the_solver_stop_a_run_before_it_begins(example, femur_mesh, tmp_path):
    path = example("femur-stance", ("    settings: {steps: 5}\n", "    settings: {steps: 5}\n" + RAW.replace("body force", "body forse")))
    (problem,) = study.check(path)
    assert problem.field == "steps[1].raw" and problem.level == "stop" and "body force" in problem.text + problem.fix
    with pytest.raises(mx.MatrixError) as error:
        mx.run(path, tmp_path / "out", mesh=femur_mesh.file)
    assert error.value.code == problem.code and not (tmp_path / "out").exists()
