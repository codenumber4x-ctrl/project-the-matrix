"""Water through a plain channel: from a new study to saved moments, in Python and on the command line."""

import csv
import re
import time
from pathlib import Path

import pytest
from conftest import wait_until

import matrix as mx
from matrix import _core
from matrix.study import check

engine = _core.engine
SPEED, AREA = 0.05, 0.02 * 0.02  # of the study that NewStudy writes for a channel
WANTED = [0.2, 0.4, 0.6, 0.8, 1.0]


def saved(folder: Path) -> dict[float, Path]:
    pairs = re.findall(r'timestep="([^"]+)" file="([^"]+)"', (folder / "result.pvd").read_text())
    return {float(moment): folder / name for moment, name in pairs}


def table(folder: Path, name: str) -> list[dict[str, float]]:
    with (folder / "tables" / f"{name}.csv").open() as file:
        return [{key: float(value) for key, value in row.items()} for row in csv.DictReader(file)]


def fields(file: Path) -> dict:
    """What our own reader finds in a result."""
    session = _core.Session("python")
    answer = session.execute("ReadResult", {"run": str(file)})[0]
    session.close()
    return answer


@pytest.fixture
def channel(tmp_path, monkeypatch, place) -> Path:
    """A study in a new project, as every interface makes it."""
    for name in ("CONFIG", "STATE", "CACHE"):
        monkeypatch.setenv(f"XDG_{name}_HOME", str(tmp_path / name.lower()))
    session = _core.Session("python")
    session.execute("NewProject", {"path": str(tmp_path / "water.matrix")})
    session.execute("NewStudy", {"name": "channel", "kind": "channel"})
    session.close()
    return tmp_path / "water.matrix/studies/channel.yaml"


def changed(study: Path, *changes: tuple[str, str]) -> Path:
    text = study.read_text()
    for old, new in changes:
        assert old in text, old
        text = text.replace(old, new)
    study.write_text(text)
    return study


def test_python_and_command_line_give_the_same_flow__part_of_TST_FLOW_130_and_TST_RUN_130(channel, command, tmp_path):
    assert check(channel) == []
    told = []
    answer = engine.start_run(channel, tmp_path / "python")
    run = engine.watch_run(tmp_path / "python", lambda step, share, text: told.append(share))
    assert run["state"] == "ok", (answer, run)
    assert told == sorted(told) and any(0.3 < share < 0.9 for share in told)  # the solver says how far it is

    other = command("run", channel, "-o", tmp_path / "command", "--json")
    assert other.code == 0, other.err

    one, two = saved(tmp_path / "python"), saved(tmp_path / "command")
    assert list(one) == pytest.approx(WANTED, rel=1e-6) and list(two) == list(one)
    for moment, file in one.items():
        assert file.read_bytes() == two[moment].read_bytes()
    assert (tmp_path / "python/settings.yaml").read_text().split("from_command")[0] == \
        (tmp_path / "command/settings.yaml").read_text().split("from_command")[0]  # fmt: skip

    for row in table(tmp_path / "python", "flow"):
        into, out = row["inlet (m^3/s)"], row["outlet (m^3/s)"]
        assert into == pytest.approx(SPEED * AREA, rel=1e-6)
        assert out == pytest.approx(-into, rel=1e-3)
        assert row["y_low (m^3/s)"] == row["z_high (m^3/s)"] == 0
    assert table(tmp_path / "python", "residuals")[-1]["time (s)"] == pytest.approx(1)

    found = fields(tmp_path / "python")
    assert found["elements"] == 50 * 10 * 10
    names = {field["name"]: field for field in found["fields"]}
    assert {"velocity", "pressure"} <= set(names)
    assert SPEED < names["velocity"]["largest"]["value"] < 2.3 * SPEED  # faster in the middle, at most as when it is steady


def test_a_stop_leaves_the_moments_that_were_finished__part_of_TST_RUN_131(channel, tmp_path):
    study = changed(channel, ("size: 2 mm", "size: 1 mm"), ("end_time: 1 s", "end_time: 10 s"), ("steps: 50", "steps: 1000"),
                    ("every: 0.2 s", "every: 0.05 s"))  # fmt: skip
    out = tmp_path / "out"
    engine.start_run(study, out)
    wait_until(lambda: (out / "openfoam/0.15/uniform/time").exists(), 120)
    start = time.monotonic()
    assert engine.stop_run(out)["state"] == "stopped"
    assert time.monotonic() - start < 10
    kept = saved(out)
    assert len(kept) >= 2 and not (out / "result.vtu").exists()  # nobody takes it for the end
    assert list(kept) == pytest.approx([0.05 * (n + 1) for n in range(len(kept))], rel=1e-6)
    for file in kept.values():
        assert fields(file)["elements"] == 100 * 20 * 20


def test_a_stopped_flow_goes_on_to_the_same_end__part_of_TST_RUN_132(channel, tmp_path):
    study = changed(channel, ("steps: 50", "steps: 400"), ("every: 0.2 s", "every: 0.1 s"))
    whole, out = tmp_path / "whole", tmp_path / "out"
    mx.run(study, whole)
    engine.start_run(study, out)
    wait_until(lambda: (out / "openfoam/0.3/uniform/time").exists(), 120)
    assert engine.stop_run(out)["state"] == "stopped"
    assert 2 <= len(saved(out)) < 10
    session = _core.Session("python")
    session.execute("ResumeRun", {"run": str(out)})
    session.close()
    assert list(saved(out)) == pytest.approx(list(saved(whole)), rel=1e-6)
    ends = [{field["name"]: field for field in fields(folder)["fields"]} for folder in (whole, out)]
    for name in ("velocity", "pressure"):
        for end in ("smallest", "largest"):
            size = ends[0][name]["largest"]["value"]
            assert ends[1][name][end]["value"] == pytest.approx(ends[0][name][end]["value"], abs=1e-6 * size)


@pytest.mark.parametrize(
    ("save", "times"),
    [("", [0.02 * (n + 1) for n in range(50)]),  # the common form of a study then saves each step
     ("outputs: {every_steps: 15}\n", [0.3, 0.6, 0.9, 1]),
     ("outputs: {at: [0.05 s, 0.25 s, 700 ms]}\n", [0.05, 0.25, 0.7, 1])],
)  # fmt: skip
def test_a_flow_is_saved_at_the_times_asked_for__part_of_TST_RUN_130(channel, tmp_path, save, times):
    mx.run(changed(channel, ("outputs: {every: 0.2 s}\n", save)), tmp_path / "out")
    assert list(saved(tmp_path / "out")) == pytest.approx(times, rel=1e-6)


INLET = "      - {kind: speed, name: incoming, where: inlet, value: [0.05 m/s, 0 m/s, 0 m/s]}\n"


@pytest.mark.parametrize(
    ("old", "new", "said"),
    [
        (INLET, "", "Nothing makes the fluid move"),
        ("where: inlet", "where: inlets", 'no region "inlets"'),
        ("where: [y_low, y_high, z_low, z_high]", "where: outlet", "still cannot be given at"),
        ("kind: pressure", "kind: temperature", "The unit of"),
        ("viscosity: 1.002 mPa*s", "", "needs a viscosity"),
        ("fluid: water", "fluid: watre", "There is no material"),
        ("box: [100 mm, 20 mm, 20 mm]", "box: [100 mm, 20 mm, 1 mm]", "thinner than two cells"),
        ("physics: flow", "physics: lightning", 'does not know the physics "lightning"'),
    ],
)
def test_a_wrong_study_is_refused_with_its_reason(channel, tmp_path, old, new, said):
    study = changed(channel, (old, new))
    problems = check(study)
    assert any(said in problem.text for problem in problems), problems
    assert all(problem.fix for problem in problems)
    with pytest.raises(mx.MatrixError):
        mx.run(study, tmp_path / "out")
    assert not (tmp_path / "out/result.vtu").exists()


def test_a_wrong_word_of_the_solver_is_told_in_its_own_words(channel, tmp_path):
    study = changed(channel, ("    physics: flow\n", "    physics: flow\n    openfoam: {system/fvSchemes: {ddtSchemes: {default: Eular}}}\n"))
    with pytest.raises(mx.MatrixError) as failed:
        mx.run(study, tmp_path / "out")
    assert "Unknown ddt type Eular" in str(failed.value)
