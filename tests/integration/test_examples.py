"""Both examples from start to finish, with wide meshes."""

import json
import re

import matrix as mx
import numpy as np
import pytest
import yaml
from conftest import fingerprint

FILES = {
    "study.yaml", "settings.yaml", "mesh.msh", "model.feb", "model.log", "messages.txt", "points.txt", "elements.txt",
    "result.vtu", "summary.json",
}  # fmt: skip


def check_folder(run, study, shape):
    assert {p.name for p in run.folder.iterdir()} == FILES
    assert (run.folder / "study.yaml").read_bytes() == study.read_bytes()
    summary = json.loads((run.folder / "summary.json").read_text("utf-8"))
    assert summary == run.summary
    # Results are passed on, so they name no folder of this computer.
    assert summary["inputs_sha256"][f"$MATRIX_ANATOMY/bodyparts3d/obj/{shape.name}"] == fingerprint(shape)
    assert summary["inputs_sha256"][study.name] == fingerprint(study)
    for name in ("summary.json", "settings.yaml"):
        assert str(study.parent) not in (run.folder / name).read_text("utf-8")
        assert str(shape.parent) not in (run.folder / name).read_text("utf-8")
    assert summary["outputs_sha256"]["result.vtu"] == fingerprint(run.folder / "result.vtu")
    assert summary["balance"]["passed"] and summary["balance"]["force_left_over"] < 1e-6
    assert all(summary["versions"].values()) and summary["warnings"]
    settings = yaml.safe_load((run.folder / "settings.yaml").read_text("utf-8"))
    assert settings["size_m"] > 0 and "from_defaults" in settings


def test_femur_stance(example, femur, tmp_path):
    """Part of TST-GEO-103: the original shape is the same before and after a study."""
    before = fingerprint(femur), sorted(p.name for p in femur.parent.iterdir())
    study = example("femur-stance", ("size: 6 mm", "size: 20 mm"), ("max_change: 0.5 mm", "max_change: 2 mm"))
    run = mx.run(study, tmp_path / "out")
    assert (fingerprint(femur), sorted(p.name for p in femur.parent.iterdir())) == before
    check_folder(run, study, femur)

    results = run.summary["results"]
    assert results["force_on_held_regions_N"]["knee"] == pytest.approx([0, 0, 684], abs=1e-3)
    assert results["movement_of_loaded_regions_m"]["hip"][2] < 0  # pressed down
    assert np.abs(run.volume_ratio - 1).max() < 0.01  # bone hardly changes
    names = re.findall(rb'Name="([^"]+)"', (run.folder / "result.vtu").read_bytes()[:4000])
    assert {b"movement (m)", b"stress (Pa)", b"von Mises stress (Pa)", b"volume ratio"} <= set(names)


def test_biceps_contraction(example, biceps, tmp_path):
    study = example("biceps-contraction", ("size: 5 mm", "size: 8 mm"), ("max_change: 0.3 mm", "max_change: 0.5 mm"))
    run = mx.run(study, tmp_path / "out")
    check_folder(run, study, biceps)

    axis = np.array(run.summary["long_axis"])
    force = {name: np.dot(pull, axis) for name, pull in run.summary["results"]["force_on_held_regions_N"].items()}
    assert force["high_tendon"] > 1  # the holder must pull outwards, so the muscle pulls inwards
    assert force["low_tendon"] == pytest.approx(-force["high_tendon"], rel=1e-6)
    assert np.linalg.norm(run.fibres, axis=1) == pytest.approx(1)
    assert b'Name="fibres"' in (run.folder / "result.vtu").read_bytes()[:4000]


def test_results_are_never_replaced_or_put_beside_the_shape(example, femur, femur_mesh, tmp_path):
    study = example("femur-stance")
    (tmp_path / "used").mkdir()
    (tmp_path / "used/notes.txt").write_text("mine")
    for folder in (tmp_path / "used", femur.parent, femur.parent / "out"):
        with pytest.raises(mx.MatrixError) as error:
            mx.run(study, folder, mesh=femur_mesh.file)
        assert error.value.code == "E-INPUT"
    assert (tmp_path / "used/notes.txt").read_text() == "mine" and not (femur.parent / "out").exists()


def test_a_mesh_of_another_shape_is_refused(example, femur_mesh, tmp_path):
    with pytest.raises(mx.MatrixError) as error:
        mx.run(example("biceps-contraction"), tmp_path / "out", mesh=femur_mesh.file)
    assert error.value.code == "E-INPUT" and "is not a mesh of" in error.value.text
