"""Muscle activation against its exact answer."""

import numpy as np
import pytest
from matrix.devices.actuators.muscle import activate
from matrix.errors import MatrixError

RISE, FALL = 0.010, 0.040  # s
ON = np.array([0.0500003, 0.2100007, 0.3000001])
OFF = np.array([0.1500009, 0.2213337, 0.3000042])
SWITCHES = np.sort(np.concatenate([ON, OFF]))
LEVELS = [1, 0] * 3


def exact(t: float) -> float:
    """Up: 1 - (1 - a0) exp(-t / rise). Down: a0 exp(-t / fall). One switch after the other."""
    a = 0.0
    for on, off in zip(ON, OFF, strict=True):
        if t <= on:
            return a
        a = 1 - (1 - a) * np.exp(-(min(t, off) - on) / RISE)
        until = min([t, *ON[ON > on]])
        if t > off:
            a *= np.exp(-(until - off) / FALL)
        if until == t:
            return a
    return a


def test_switched_on_and_off():
    """TST-EQN-103: the error is below 1e-6 at every time, and each switch is within 1e-6 s."""
    times = np.concatenate([np.linspace(0, 0.6, 50_001), SWITCHES, SWITCHES + 1e-7, SWITCHES - 1e-7])
    answer = activate(SWITCHES, LEVELS, times)
    error = np.abs(answer - [exact(t) for t in times]).max()

    # Seen from the answer alone: activation is lowest at a switch on, and highest at a switch off.
    late = []
    for on, off, before, after in zip(ON, OFF, [0, *OFF], [*ON[1:], 0.6], strict=False):
        around = np.linspace((before + on) / 2, (on + off) / 2, 400_001)
        rising = np.flatnonzero(np.diff(activate(SWITCHES, LEVELS, around)) > 0)[0]
        late.append(around[rising] - on)
        around = np.linspace((on + off) / 2, (off + after) / 2, 400_001)
        late.append(around[activate(SWITCHES, LEVELS, around).argmax()] - off)
    print(f"largest error {error:.1e}, latest switch {np.abs(late).max():.1e} s")
    assert error < 1e-6
    assert np.abs(late).max() < 1e-6


def test_part_of_full_command():
    """A command of 0.6, then 0.2: up with the fast time, down with the slow one, and never past the command."""
    after = activate([0, 0.02], [0.6, 0.2], [0.02, 0.06, 10])
    top = 0.6 * (1 - np.exp(-2))
    assert after == pytest.approx([top, 0.2 + (top - 0.2) * np.exp(-1), 0.2], abs=1e-12)


@pytest.mark.parametrize("times, levels", [([0, 0], [1, 0]), ([0], [1, 0]), ([0], [1.2]), ([0], [np.nan]), ([], []), ([np.nan], [1])])
def test_impossible_commands_are_refused(times, levels):
    with pytest.raises(MatrixError) as error:
        activate(times, levels, [0.1])
    assert error.value.code == "E-INPUT"
