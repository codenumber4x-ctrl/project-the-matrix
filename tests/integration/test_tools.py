"""The tools and the results from Python: thin, but each function must reach its command."""

from pathlib import Path

import matrix as mx
import numpy as np
import pytest
from matrix import _core
from matrix.results import open_run
from matrix.tools import Tools


@pytest.fixture(scope="module", autouse=True)
def own_folders(tmp_path_factory):
    """No test may change the settings of the person who runs it."""
    with pytest.MonkeyPatch.context() as patch:
        for name in ("CONFIG", "CACHE", "STATE", "DATA"):
            patch.setenv(f"XDG_{name}_HOME", str(tmp_path_factory.mktemp(name.lower())))
        yield


@pytest.fixture(scope="module")
def run(femur_mesh, tmp_path_factory):
    study = Path(__file__).parents[2] / "examples/femur-stance.yaml"
    folder = mx.run(study, tmp_path_factory.mktemp("runs"), mesh=femur_mesh.file).folder
    return open_run(folder)


def test_tools_are_listed_and_searched():
    tools = Tools()
    assert {"febio", "ftetwild", "paraview"} <= {one["name"] for one in tools.list()}
    about = tools.febio.describe("neo-Hookean")
    assert {one["name"] for one in about["settings"]} >= {"E", "v"}
    assert about["label"] == "Tested"
    assert "neo-Hookean" in [one["name"] for one in tools.febio.search("neo-hookean")]
    with pytest.raises(mx.MatrixError, match="neo-Hookean"):
        tools.febio.describe("neo-Hokean")


def test_options_belong_to_the_project(tmp_path):
    session = _core.Session("python")
    session.execute("NewProject", {"folder": str(tmp_path / "project")})
    options = Tools(session).febio.options
    name = "solver/solid.dtol"
    standard = options[name]
    options[name] = 1e-6
    assert options[name] == 1e-6 != standard
    assert list(options) == [name]
    session.execute("Undo")
    assert options[name] == standard
    options[name] = 1e-5
    del options[name]
    assert options[name] == standard
    assert len(options) == 0


def test_a_tool_runs_with_its_own_words(tmp_path):
    told = Tools().ftetwild.run("--help", folder=tmp_path)
    assert told["exit_code"] == 0
    assert "--epsr" in told["text"]


def test_a_filter_of_paraview_works_on_a_result(run, tmp_path):
    new = tmp_path / "points.csv"
    Tools().paraview.call("ElevationFilter", run.folder / "result.vtu", new, LowPoint=[0, 0, 0], HighPoint=[0, 0, 1])
    assert "Elevation" in new.read_text().splitlines()[0]


def test_fields_are_arrays_that_agree_with_the_commands(run):
    mises, stress = run.field("von Mises stress"), run.field("stress")
    assert mises.shape == (len(run.centres),)
    assert stress.shape == (len(mises), 6)
    assert run.field("movement").shape == run.points.shape
    assert run.units["stress"] == "Pa"
    xx, yy, zz, xy, yz, xz = stress.T
    again = np.sqrt(((xx - yy) ** 2 + (yy - zz) ** 2 + (zz - xx) ** 2) / 2 + 3 * (xy**2 + yz**2 + xz**2))
    np.testing.assert_allclose(again, mises, rtol=1e-4)

    top = run.find("von Mises stress", largest=3)
    assert [one["value"] for one in top] == sorted(mises, reverse=True)[:3]
    np.testing.assert_allclose(top[0]["place_m"], run.centres[top[0]["element"]])
    assert run.value("von Mises stress", [f"{x} m" for x in top[0]["place_m"]]) == [top[0]["value"]]
    with pytest.raises(mx.MatrixError, match="stress"):
        run.field("stres")


def test_a_result_is_saved_and_checked(run, tmp_path):
    lines = run.table(tmp_path / "stress.csv", "von Mises stress").read_text().splitlines()
    assert run.id in lines[0]
    assert "(Pa)" in lines[1]
    assert len(lines) == 2 + len(run.centres)
    assert run.picture(tmp_path / "bone.png", size="200 x 150").read_bytes().startswith(b"\x89PNG")
    assert run.export(tmp_path / "bone.vtkhdf")[0].stat().st_size > 1000
    assert sum(run.plot("von Mises stress", count=10)["y"][0]["values"]) == len(run.centres)
    assert run.checks()["passed"] is True
    assert run.compare(run)["settings"] == []
    with pytest.raises(mx.MatrixError) as refused:
        run.table(tmp_path / "stress.csv", "stress")
    assert refused.value.code == "E-DECLINED"
