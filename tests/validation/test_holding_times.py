"""How long a force can be held, against published measurements."""

import numpy as np
from matrix.devices.actuators.muscle import Fatigue, tire

# Holding time in s = b0 x level^b1. Frey Law and Avin 2010, table 2, from 194 studies.
# https://doi.org/10.1080/00140130903389068
ALL_JOINTS = (21.92, -1.98)
JOINTS = {
    "ankle": (34.71, -2.06), "trunk": (22.69, -2.27), "elbow": (17.98, -2.21),
    "grip": (33.55, -1.61), "knee": (19.38, -1.88), "shoulder": (14.86, -1.83),
}  # fmt: skip
SETS = np.array([0.3, 0.4, 0.6, 0.7])  # docs/references/muscle-data.md: these levels set the model
JUDGES = [0.2, 0.5, 0.8]  # and these judge it


def published(curve, level):
    return curve[0] * level ** curve[1]


def set_from_measurements() -> Fatigue:
    """The rates whose holding times are nearest to the published ones, by trying many.

    Time until the tired share reaches 1 - T, at which too few units are left:
    -ln(1 - (1 - T) R / (F T)) / R.
    """
    tiring, recovery = np.meshgrid(np.geomspace(0.002, 0.05, 400), np.geomspace(1e-5, 0.01, 400), indexing="ij")
    miss = np.zeros_like(tiring)
    for level in SETS:
        left = 1 - (1 - level) * recovery / (tiring * level)
        time = np.where(left > 0, -np.log(np.where(left > 0, left, 1)) / recovery, 1e9)
        miss += np.log(time / published(ALL_JOINTS, level)) ** 2
    best = np.unravel_index(miss.argmin(), miss.shape)
    return Fatigue(tiring=float(tiring[best]), recovery=float(recovery[best]))


def holding_time(level: float, muscle: Fatigue) -> float:
    """The end as the paper of the model has it: resting and active units together are below the target."""
    groups = tire(np.full(2000, level), 1.0, muscle)
    return float(np.argmax(groups[:, 0] + groups[:, 1] < level))


def test_holding_times():
    """TST-MUS-107: 20, 50, and 80 % of full force, inside the range between the six published joints."""
    muscle = set_from_measurements()
    print(f"\nset from {SETS}: F = {muscle.tiring:.5f}, R = {muscle.recovery:.6f} per s")
    for level in JUDGES:
        times = [published(curve, level) for curve in JOINTS.values()]
        held = holding_time(level, muscle)
        print(f"{level:.0%}: {held:.0f} s, published {min(times):.1f} to {max(times):.1f} s, all joints {published(ALL_JOINTS, level):.0f} s")
        assert min(times) <= held <= max(times)


def test_the_published_rates_give_published_times():
    """The rates that the program uses when nobody gives others."""
    for level in JUDGES:
        times = [published(curve, level) for curve in JOINTS.values()]
        assert min(times) <= holding_time(level, Fatigue()) <= max(times)
