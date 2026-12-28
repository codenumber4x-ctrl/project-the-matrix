"""Command to activation, and tiring, of human muscle. Published models, in seconds and shares of full force."""

import math
from dataclasses import dataclass

import numpy as np

from matrix.errors import MatrixError


def shares(name: str, values) -> np.ndarray:
    values = np.asarray(values, float)
    if not (values.size and np.all((values >= 0) & (values <= 1))):
        raise MatrixError("E-INPUT", f"The {name} is not from 0 to 1 everywhere", "Give shares of the full force")
    return values


def activate(switch_times_s, levels, times_s, rise_s: float = 0.010, fall_s: float = 0.040) -> np.ndarray:
    """Activation at `times_s`, when the command changes to `levels` at `switch_times_s`. At rest before the first.

    da/dt = (u - a) / tau, where tau is `rise_s` while u > a, else `fall_s`. The form is that of Thelen 2003,
    https://doi.org/10.1115/1.1531112, without its factor 0.5 + 1.5 a, so both times are constant. Their
    values are from Zajac 1989 and Winters 1990, as in OpenSim's "First-Order Activation Dynamics".

    The command is constant between two switches, and activation never passes it. So each piece is one
    exponential, and the answer is exact at any time.
    """
    starts, levels = np.asarray(switch_times_s, float), shares("command", levels)
    if starts.shape != levels.shape or not np.isfinite(starts).all() or np.any(np.diff(starts) <= 0):
        raise MatrixError("E-INPUT", "The switch times do not fit the command", "Give one later time for each level")
    if not (rise_s > 0 and fall_s > 0):
        raise MatrixError("E-INPUT", f"Rise is {rise_s} s and fall is {fall_s} s", "Give times above 0")

    def move_on(before, level, seconds):
        return level + (before - level) * np.exp(-seconds / np.where(level > before, rise_s, fall_s))

    at_start = [0.0]  # activation at the start of each piece
    for level, seconds in zip(levels, np.diff(starts), strict=False):
        at_start.append(float(move_on(at_start[-1], level, seconds)))
    times = np.asarray(times_s, float)
    piece = np.searchsorted(starts, times, side="right") - 1  # -1 before the first switch
    seconds = np.where(piece < 0, 0.0, times - starts[piece])
    return np.where(piece < 0, 0.0, move_on(np.asarray(at_start)[piece], levels[piece], seconds))


@dataclass(frozen=True)
class Fatigue:
    """Rates per second. The values for any joint: Frey-Law 2012, https://doi.org/10.1016/j.jbiomech.2012.04.018,
    table 1, and for rest: Looft 2018, https://pmc.ncbi.nlm.nih.gov/articles/PMC6092960/"""

    tiring: float = 0.00970  # F
    recovery: float = 0.00091  # R
    rest_factor: float = 15.0  # r. Recovery is this much faster while nothing is asked
    calling: float = 10.0  # L. How fast units follow the demand


def tire(demand, every_s: float, muscle: Fatigue = Fatigue()) -> np.ndarray:
    """Shares of resting, active, and tired units: one row at the start, and one after each value of `demand`.

    Each value holds for `every_s`. The active share is the force that the muscle can give.
    Equations 1 to 6 of Frey-Law 2012, starting rested, solved with the classical Runge-Kutta method.
    """
    demand = shares("demand", demand)
    if not 0 < every_s < math.inf:
        raise MatrixError("E-INPUT", f"One value holds for {every_s} s", "Give a time above 0")
    parts = math.ceil(every_s * muscle.calling / 0.2)  # small beside the fastest change
    h = every_s / parts

    def rates(resting, active, tired, target):
        lacking = target - active
        called = muscle.calling * (min(lacking, resting) if lacking > 0 else lacking)
        tiring = muscle.tiring * active
        recovering = muscle.recovery * (1.0 if target > 0 else muscle.rest_factor) * tired
        return recovering - called, called - tiring, tiring - recovering

    now = (1.0, 0.0, 0.0)
    rows = [now]
    for target in demand.tolist():
        for _ in range(parts):
            a = rates(*now, target)
            b = rates(*(x + h / 2 * k for x, k in zip(now, a, strict=True)), target)
            c = rates(*(x + h / 2 * k for x, k in zip(now, b, strict=True)), target)
            d = rates(*(x + h * k for x, k in zip(now, c, strict=True)), target)
            now = tuple(x + h / 6 * (p + 2 * q + 2 * r + s) for x, p, q, r, s in zip(now, a, b, c, d, strict=True))
        rows.append(now)
    return np.array(rows)
