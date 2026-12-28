"""The whole ear against measurements in people, from one run of the example. Limits: examples/hearing-measured.yaml.

A known failure stays a failure in the results. Here it is expected, with its value, so that any change is noticed.
A limit is never changed, and no value is set, to make one pass.
"""

import csv
import sys
from pathlib import Path

import pytest
import yaml

EXAMPLES = Path(__file__).resolve().parents[2] / "examples"
sys.path.insert(0, str(EXAMPLES))

import hearing  # noqa: E402

KNOWN_FAILURES = {
    "Impedance of the cochlea at 125 Hz, against the mean": -12.4,
    "Sharpness at 1000 Hz": 10.6, "Sharpness at 2000 Hz": 18.7,
    "Sharpness at 4000 Hz": 36.3, "Sharpness at 8000 Hz": 45.3,
    "Rate of the nerve without sound": 45.9,
    "Delay of a quiet tone of 1000 Hz": 2.25, "Delay of a quiet tone of 2000 Hz": 1.40,
    "Delay of a quiet tone of 4000 Hz": 1.04, "Delay of a quiet tone of 8000 Hz": 0.89,
    "Onset of 2000 Hz, without amplifier": 0.72, "Onset of 4000 Hz, without amplifier": 0.37,
    "Onset of 2000 Hz, amplifier set by the level": 0.84, "Onset of 4000 Hz, amplifier set by the level": 0.42,
    "Fast adaptation at 40 dB": 4.83, "Fast adaptation at 60 dB": 3.77, "Fast adaptation at 70 dB": 3.59,
    "Hearing threshold at 125 Hz": 32.0, "Hearing threshold at 3150 Hz": 5.3, "Hearing threshold at 4000 Hz": 8.2,
}  # fmt: skip


@pytest.fixture(scope="module")
def run(tmp_path_factory):
    folder = tmp_path_factory.mktemp("hearing") / "run"
    return folder, hearing.main(folder, EXAMPLES / "hearing.yaml", 2)


def test_everything_else_agrees_with_people(run):
    rows = run[1]["comparison"]
    assert len(rows) == 53
    assert [row["what"] for row in rows if not row["passes"] and row["what"] not in KNOWN_FAILURES] == []


@pytest.mark.parametrize("what", KNOWN_FAILURES)
def test_known_failure(run, what):
    row = next(row for row in run[1]["comparison"] if row["what"] == what)
    assert row["value"] == pytest.approx(KNOWN_FAILURES[what], rel=0.03)
    if not row["passes"]:
        pytest.xfail(f"{row['value']:.3g}, limits {row['low']:.3g} to {row['high']:.3g} {row['unit']}")
    pytest.fail("It passes now. Find out why, then take it off the list")


def test_the_fitted_threshold_is_where_it_was_fitted(run):
    """At 1 kHz the gain of the hair bundle was set to the median of people, 2.4 dB. This is no comparison."""
    assert run[1]["threshold_dB"]["1000"] == pytest.approx(2.4, abs=0.5)


def test_the_folder_holds_tables_and_pictures(run):
    folder, summary = run
    pictures = {"wave", "place-map", "middle-ear", "receptor-potential", "threshold", "nerve"}
    assert {p.name for p in folder.iterdir()} == {f"{name}.svg" for name in pictures} | {
        "tones.csv", "pulses.csv", "comparison.csv", "summary.json", "hearing.yaml", "hearing-measured.yaml"}  # fmt: skip
    settings = yaml.safe_load((EXAMPLES / "hearing.yaml").read_text("utf-8"))["sound"]
    with (folder / "tones.csv").open(encoding="utf-8") as file:
        rows = list(csv.DictReader(file))
    assert len(rows) == len(settings["frequencies_Hz"]) * len(settings["levels_dB"])
    assert summary["failed"] == len(summary["failures"])


def test_missing_shapes_are_said_and_change_nothing(tmp_path):
    settings = yaml.safe_load((EXAMPLES / "hearing.yaml").read_text("utf-8"))
    settings["shapes"]["folder"] = str(tmp_path)
    assert "not here" in hearing.compare_shapes(settings)["remark"]
