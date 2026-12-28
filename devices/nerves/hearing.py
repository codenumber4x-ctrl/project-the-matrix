"""Voltage of an inner hair cell to pulses in the fibres of the hearing nerve.

The synapse with three stores of Verhulst, Altoe, and Vasilkov 2018, written anew from the paper. A share of released
packets makes no pulse, because the fibre is not ready again. Values come from animals or are fitted by the authors.
"""

from dataclasses import dataclass

import numpy as np

from matrix.devices.values import unit


@dataclass(frozen=True)
class Nerve:
    """Lists have one value for each kind of fibre."""

    release_most: list = unit("1/s")
    release_at_rest: list = unit("1/s")
    fibres: list = unit("1")  # at one place
    voltage_slope: float = unit("V")
    calcium_time: float = unit("s")
    refill_reserve: float = unit("1/s")
    refill_ready: float = unit("1/s")
    reserve_size: float = unit("1")
    ready_size: float = unit("1")
    refractory_time: float = unit("s")  # nothing at all for this long, then as long on average until ready


@dataclass(frozen=True)
class Stores:
    """Packets in the reserve and ready to go, and the opening of the calcium channels, for each cell."""

    reserve: np.ndarray
    ready: np.ndarray
    opening: np.ndarray


def half_voltage(nerve: Nerve, kind: int, rest_V: float) -> float:
    most, rest = nerve.release_most[kind], nerve.release_at_rest[kind]
    return rest_V + nerve.voltage_slope * np.log((most - rest) / rest)


def release(nerve: Nerve, kind: int, voltage_V: np.ndarray, rest_V: float, step_s: float) -> tuple[np.ndarray, Stores]:
    """Packets released each second, for cells (first axis) over time (second axis), and what is left at the end.

    The paper leaves out the division by the packets that are ready at rest. The units need it.
    """
    goals = np.sqrt(1 / (1 + np.exp(-(voltage_V - half_voltage(nerve, kind, rest_V)) / nerve.voltage_slope)))
    most, at_rest = nerve.release_most[kind], nerve.release_at_rest[kind]
    reserve = np.full(len(goals), nerve.reserve_size * (1 - at_rest / nerve.refill_reserve))
    ready_at_rest = nerve.ready_size * (reserve[0] / nerve.reserve_size - at_rest / nerve.refill_ready)
    ready = np.full(len(goals), ready_at_rest)
    opening = np.full(len(goals), np.sqrt(at_rest / most))
    follow = -np.expm1(-step_s / nerve.calcium_time)
    kept = np.empty_like(goals)
    for count in range(goals.shape[1]):
        released = most * opening**2 * ready / ready_at_rest
        moved = nerve.refill_ready * np.maximum(reserve / nerve.reserve_size - ready / nerve.ready_size, 0)
        kept[:, count] = released
        reserve = reserve + step_s * (nerve.refill_reserve * (1 - reserve / nerve.reserve_size) - moved)
        ready = ready + step_s * (moved - released)
        opening = opening + follow * (goals[:, count] - opening)
    return kept, Stores(reserve, ready, opening)


def steady_rate(nerve: Nerve, release_per_s):
    """Pulses each second when the release never changes: one packet, one dead time, one wait on average."""
    return release_per_s / (1 + 2 * release_per_s * nerve.refractory_time)


def pulse_rate(nerve: Nerve, release_per_s: np.ndarray, step_s: float) -> np.ndarray:
    """Mean pulses each second of many equal fibres, over time.

    `waiting` is the share of fibres past the dead time but not ready. A fibre enters it when its dead time ends.
    The published code multiplies this share by a factor that its own equation 15 does not have. We follow the equation.
    """
    dead_steps = round(nerve.refractory_time / step_s)
    at_rest = steady_rate(nerve, release_per_s[:, 0])
    fired = np.empty((release_per_s.shape[1] + dead_steps, len(release_per_s)))  # shares of all fibres
    fired[:dead_steps] = at_rest * step_s
    leave = np.exp(-step_s / nerve.refractory_time)
    enter = (1 - leave) * nerve.refractory_time / step_s  # what is left of those that enter evenly over a step
    waiting = at_rest * nerve.refractory_time
    dead = at_rest * step_s * dead_steps
    for count, released in enumerate(release_per_s.T * step_s):
        now = (1 - dead - waiting) * released
        waiting = leave * waiting + enter * fired[count]
        dead = dead + now - fired[count]
        fired[count + dead_steps] = now
    return fired[dead_steps:].T / step_s


def pulses(nerve: Nerve, release_per_s: np.ndarray, step_s: float, chance: np.random.Generator) -> np.ndarray:
    """One fibre for each row, drawn at random: true at the steps in which it fires. All fibres start ready."""
    ready_at = np.zeros(len(release_per_s))
    fires = np.zeros(release_per_s.shape, bool)
    for count, released in enumerate(release_per_s.T * step_s):
        now = (chance.random(len(ready_at)) < released) & (ready_at <= count * step_s)
        fires[:, count] = now
        waits = nerve.refractory_time * (1 + chance.exponential(size=int(now.sum())))
        ready_at[now] = count * step_s + waits
    return fires
