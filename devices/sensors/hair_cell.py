"""Shear in the cochlea to the voltage of an inner hair cell.

The circuit of Verhulst, Altoe, and Vasilkov 2018, appendix A, written anew from the paper. Its values come from
animals: nobody has measured this cell in people.
"""

from dataclasses import dataclass

import numpy as np

from matrix.devices.values import unit


@dataclass(frozen=True)
class HairCell:
    bundle_gain: float = unit("s")  # movement of the hair bundle for each m/s of shear
    capacitance: float = unit("F")
    channel_conductance: float = unit("S")
    channel_voltage: float = unit("V")
    channel_offset: float = unit("m")
    channel_slope_outer: float = unit("m")  # s0
    channel_slope_inner: float = unit("m")  # s1
    channel_time: float = unit("s")
    potassium_conductance: float = unit("S")  # of the fast and of the slow channels, each
    potassium_half_voltage: float = unit("V")
    potassium_slope: float = unit("V")
    fast_voltage: float = unit("V")
    slow_voltage: float = unit("V")
    fast_time: float = unit("s")
    slow_time: float = unit("s")

    def channels_open(self, bundle_m):
        """Share of the channels at the hairs that are open, after a long time."""
        away = self.channel_offset - np.asarray(bundle_m, float)
        outer, inner = (
            np.exp(np.minimum(away / slope, 300)) for slope in (self.channel_slope_outer, self.channel_slope_inner)
        )
        return 1 / (1 + outer * (1 + inner))

    def potassium_open(self, voltage_V):
        return 1 / (1 + np.exp(-(np.asarray(voltage_V, float) - self.potassium_half_voltage) / self.potassium_slope))

    def current(self, voltage_V, channels, fast, slow):
        """Out of the cell, in A."""
        return (
            self.channel_conductance * channels * (voltage_V - self.channel_voltage)
            + self.potassium_conductance * (fast * (voltage_V - self.fast_voltage) + slow * (voltage_V - self.slow_voltage))
        )  # fmt: skip

    def steady_voltage(self, bundle_m: float = 0.0) -> float:
        """Where no current is left. The current only grows with the voltage, so halving finds it."""
        low, high = self.slow_voltage, self.channel_voltage
        for _ in range(60):
            middle = (low + high) / 2
            open_share = self.potassium_open(middle)
            if self.current(middle, self.channels_open(bundle_m), open_share, open_share) > 0:
                high = middle
            else:
                low = middle
        return (low + high) / 2


def bundle_movement(cell: HairCell, shear_speed: np.ndarray) -> np.ndarray:
    """In m. Movement towards the scala vestibuli opens the channels, so the sign turns."""
    return -cell.bundle_gain * shear_speed


def voltage(cell: HairCell, bundle_m: np.ndarray, step_s: float) -> np.ndarray:
    """In V, for any number of cells (first axis) over time (second axis), starting at rest.

    Over one step, each part moves towards its goal as an exponential, which is stable for any step. The channels stand
    half a step before the voltage, so the error falls with the square of the step.
    """
    goals = cell.channels_open(bundle_m)
    now = np.full(len(goals), cell.steady_voltage())
    channels = np.full(len(goals), float(cell.channels_open(0.0)))
    fast = cell.potassium_open(now)
    slow = fast
    follow_channels, follow_fast, follow_slow = (
        -np.expm1(-step_s / time) for time in (cell.channel_time, cell.fast_time, cell.slow_time)
    )
    kept = np.empty_like(goals)
    for count in range(goals.shape[1]):
        kept[:, count] = now
        channels = channels + follow_channels * (goals[:, count] - channels)
        open_share = cell.potassium_open(now)
        fast = fast + follow_fast * (open_share - fast)
        slow = slow + follow_slow * (open_share - slow)
        conductance = cell.channel_conductance * channels + cell.potassium_conductance * (fast + slow)
        goal = now - cell.current(now, channels, fast, slow) / conductance
        now = goal + (now - goal) * np.exp(-step_s * conductance / cell.capacitance)
    return kept
