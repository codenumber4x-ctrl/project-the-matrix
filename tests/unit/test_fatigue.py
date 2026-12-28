"""The three groups of a tiring muscle."""

import numpy as np
import pytest
from matrix.devices.actuators.muscle import Fatigue, tire
from matrix.errors import MatrixError


def test_groups_add_up():
    """TST-MUS-108: 10 minutes with a changing demand, with rest and full force in it."""
    random = np.random.default_rng(108)
    demand = np.repeat(random.choice([0, 0.1, 0.35, 0.7, 1], 120), 50)  # a new one every 5 s
    demand[3000:] = 0.5 + 0.5 * np.sin(np.arange(3000) / 40)  # then smoothly
    groups = tire(demand, 0.1)
    assert len(groups) == 6001  # 600 s
    error = np.abs(groups.sum(axis=1) - 1).max()
    print(f"largest error of the sum {error:.1e}")
    assert error < 1e-9
    assert groups.min() >= 0 and groups.max() <= 1
    assert groups[:, 2].max() > 0.3  # it did tire


def test_held_force_follows_its_exact_answer():
    """While enough units rest, the equations are linear: active A = m (1 - exp(-(L + F) t)), with m = L T / (L + F)."""
    muscle = Fatigue()
    F, R, L, target = muscle.tiring, muscle.recovery, muscle.calling, 0.3
    t = np.arange(201.0)
    m, k = L * target / (L + F), L + F
    active = m * (1 - np.exp(-k * t))
    tired = F * m * ((1 - np.exp(-R * t)) / R - (np.exp(-R * t) - np.exp(-k * t)) / (k - R))
    groups = tire(np.full(200, target), 1.0)
    assert groups[:, 1] == pytest.approx(active, abs=1e-5)
    assert groups[:, 2] == pytest.approx(tired, abs=1e-5)


def test_rest_recovers_15_times_faster():
    muscle = Fatigue()
    groups = tire([*np.ones(100), *np.zeros(100)], 1.0)
    rested = groups[110:]  # the last active units have been let go
    speed = -np.log(rested[-1, 2] / rested[0, 2]) / (len(rested) - 1)
    assert speed == pytest.approx(15 * muscle.recovery, rel=1e-6)


@pytest.mark.parametrize("demand, every_s", [([1.1], 1), ([-0.1], 1), ([np.nan], 1), ([], 1), ([0.5], 0), ([0.5], np.nan)])
def test_impossible_demands_are_refused(demand, every_s):
    with pytest.raises(MatrixError) as error:
        tire(demand, every_s)
    assert error.value.code == "E-INPUT"
