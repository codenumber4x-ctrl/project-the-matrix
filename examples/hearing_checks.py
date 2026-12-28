"""What the ear model gives and what was measured in people, compared. Used by hearing.py and by the tests."""

import numpy as np

from matrix.devices.sensors.cochlea import move, solve_tones
from matrix.devices.sensors.ear import Ear, hair_cells_and_nerve, tone
from matrix.devices.sensors.outer_ear import amplitude


def decibel(ratio) -> np.ndarray:
    return 20 * np.log10(np.abs(ratio))


def stapes_velocity(ear: Ear, frequency_Hz) -> np.ndarray:
    """m/s for each Pa at the eardrum, with the full amplifier, as for a quiet sound."""
    return ear.middle_ear.velocities(frequency_Hz, solve_tones(ear.line, frequency_Hz).impedance)["stapes"]


def partition_pressure(ear: Ear, frequency_Hz) -> np.ndarray:
    """Pressure across the partition at the base, for each Pa at the eardrum."""
    impedance = solve_tones(ear.line, frequency_Hz).impedance
    flow = ear.middle_ear.velocities(frequency_Hz, impedance)["stapes"] * ear.middle_ear.footplate_area
    return impedance * flow


def matching_point(ear: Ear, frequency_Hz: float) -> int:
    """Number of the point that a quiet tone moves most, by the shear that drives the hair cells."""
    return int(np.abs(solve_tones(ear.line, frequency_Hz).shear[0]).argmax())


def mapped_place(frequency_Hz, length_m: float):
    """Distance from the base in m. Greenwood's map of the human cochlea."""
    return length_m * (1 - np.log10(np.asarray(frequency_Hz) / 165.4 + 0.88) / 2.1)


def tuning(ear: Ear, frequency_Hz: float, part: str = "partition") -> float:
    """Sharpness at the place of this tone, for the speed of a part over that of the stirrup."""
    return sharpness(ear, matching_point(ear, frequency_Hz), frequency_Hz, part)


def sharpness(ear: Ear, point: int, near_Hz: float, part: str) -> float:
    """Frequency of the peak over the width of a rectangle with the same height and area."""
    frequency = near_Hz * np.linspace(0.02, 3, 1500)
    power = np.abs(getattr(solve_tones(ear.line, frequency), part)[:, point]) ** 2
    return float(frequency[power.argmax()] * power.max() / np.trapezoid(power, frequency))


def swing(signal: np.ndarray, frequency_Hz: float, step_s: float) -> np.ndarray:
    """Amplitude and phase over the last axis, from as many whole periods as fit."""
    steps = signal.shape[-1]
    whole = round(np.floor(steps * step_s * frequency_Hz + 1e-6) / frequency_Hz / step_s)
    times = np.arange(steps - whole, steps) * step_s
    return 2 * (signal[..., steps - whole :] * np.exp(-2j * np.pi * frequency_Hz * times)).mean(axis=-1)


def tone_delay(ear: Ear, frequencies_Hz, level_dB: float) -> dict:
    """In ms, from stirrup to the matching place, from the phases of two tones 2 % above and below."""
    pairs = [(f, f * side) for f in frequencies_Hz for side in (0.98, 1.02)]
    sounds = np.concatenate([tone(g, amplitude(level_dB), ear.step_s, 0.06, 0.005) for _, g in pairs])
    points = [matching_point(ear, f) for f in frequencies_Hz]
    motion = move(ear.middle_ear, ear.line, sounds, ear.step_s, points)
    late = round(0.03 / ear.step_s)
    delays = {}
    for number, f in enumerate(frequencies_Hz):
        turns = []
        for row in (2 * number, 2 * number + 1):
            g = pairs[row][1]
            place = swing(np.diff(motion.partition[row, late - 1 :, number]) / ear.step_s, g, ear.step_s)
            stapes = swing(motion.stapes_speed[row, late:], g, ear.step_s)
            turns.append(np.angle(place / stapes) / (2 * np.pi))
        delays[f] = float((turns[0] - turns[1]) % 1 / (0.04 * f) * 1e3)
    return delays


def pip(frequency_Hz: float, whole_cycles: int, step_s: float, length_s: float) -> np.ndarray:
    """One cycle of rise and one of fall, each half a Blackman window, with whole cycles between."""
    cycles = np.arange(round(length_s / step_s)) * step_s * frequency_Hz
    edge = np.clip(np.minimum(cycles, whole_cycles + 2 - cycles), 0, 1)
    return (0.42 - 0.5 * np.cos(np.pi * edge) + 0.08 * np.cos(2 * np.pi * edge)) * np.sin(2 * np.pi * cycles)


def pip_onset(ear: Ear, whole_cycles: dict, level_dB: float, gain: float | None) -> dict:
    """In ms, until the partition at the matching place reaches 10 % of its largest movement."""
    pips = np.array([pip(f, cycles, ear.step_s, 0.025) for f, cycles in whole_cycles.items()]) * amplitude(level_dB)
    points = [matching_point(ear, f) for f in whole_cycles]
    partition = np.abs(move(ear.middle_ear, ear.line, pips, ear.step_s, points, gain=gain).partition)
    own = [partition[row, :, row] for row in range(len(points))]
    return {f: float(np.argmax(y >= 0.1 * y.max()) * ear.step_s * 1e3) for f, y in zip(whole_cycles, own, strict=True)}


def rate_at_rest(ear: Ear) -> float:
    """Mean of all fibres, in pulses each second."""
    rates = hair_cells_and_nerve(ear, np.zeros((1, 2, 1)))[2][:, 0, 0, 0]
    return float(np.average(rates, weights=ear.nerve.fibres))


def fast_adaptation(ear: Ear, levels_dB, frequency_Hz: float = 4000, length_s: float = 0.15) -> dict:
    """Time constant in ms. Two exponentials and a constant are fitted from the peak on, as by Huet 2022."""
    sounds = tone(frequency_Hz, amplitude(levels_dB), ear.step_s, length_s, 0.0025)
    motion = move(ear.middle_ear, ear.line, sounds, ear.step_s, [matching_point(ear, frequency_Hz)], ear.keep_every)
    rates = hair_cells_and_nerve(ear, motion.shear_speed)[2][:, :, :, 0]
    mean = np.tensordot(np.array(ear.nerve.fibres) / sum(ear.nerve.fibres), rates, 1)
    span = round(0.001 / ear.slow_step_s)
    found = {}
    for level, rate in zip(levels_dB, mean, strict=True):
        smooth = np.convolve(rate, np.ones(span) / span, "valid")
        falling = smooth[smooth.argmax() :: 20]
        found[level] = fit_two_times(falling, 20 * ear.slow_step_s) * 1e3
    return found


def fit_two_times(values: np.ndarray, step_s: float) -> float:
    """The faster time in s of the best a exp(-t / fast) + b exp(-t / slow) + c, by trying many pairs."""
    times = np.arange(len(values)) * step_s
    best = (np.inf, 0.0)
    for fast in np.geomspace(0.5e-3, 15e-3, 70):
        for slow in np.geomspace(15e-3, 0.3, 20):
            shapes = np.stack([np.exp(-times / fast), np.exp(-times / slow), np.ones_like(times)], axis=1)
            miss = values - shapes @ np.linalg.lstsq(shapes, values)[0]
            best = min(best, (float(miss @ miss), fast))
    return best[1]


def threshold(levels_dB, added_rate, wanted: float) -> float:
    """Level at which the rate has risen by `wanted`. Between two levels, the logarithm of the rise is a straight line."""
    added = np.asarray(added_rate, float)
    if added[0] >= wanted or added.max() < wanted:
        return float("nan")
    first = int(np.argmax(added >= wanted))
    low, high = np.log(np.maximum(added[first - 1 : first + 1], 1e-6))
    share = (np.log(wanted) - low) / (high - low)
    return float(levels_dB[first - 1] + share * (levels_dB[first] - levels_dB[first - 1]))


def row(what: str, unit: str, value: float, limits, group: dict) -> dict:
    low, high = (float(x) for x in limits)
    return {"what": what, "unit": unit, "value": float(value), "low": low, "high": high,
            "passes": bool(low <= value <= high), "source": group["source"], "note": group["note"]}  # fmt: skip


def compare_quiet(ear: Ear, measured: dict) -> list[dict]:
    """All comparisons that need no calculation in time."""
    rows = []
    group = measured["stapes_velocity"]
    speeds = decibel(stapes_velocity(ear, list(group["limits"])) / 1e-6)
    for (f, limits), value in zip(group["limits"].items(), speeds, strict=True):
        rows.append(row(f"Speed of the stirrup at {f} Hz", "dB re 1 um/s/Pa", value, limits, group))
    group = measured["partition_pressure"]
    peak = decibel(partition_pressure(ear, np.geomspace(500, 2000, 60))).max()
    rows.append(row("Largest pressure gain across the partition", "dB", peak, group["limits"], group))
    group = measured["cochlea_impedance"]
    f = np.array(group["frequencies"], float)
    mass = 2j * np.pi * f * group["mass"]
    ratio = solve_tones(ear.line, f).impedance / (group["resistance"] * mass / (group["resistance"] + mass))
    for frequency, value in zip(group["frequencies"], decibel(ratio), strict=True):
        limits = (-group["spread_dB"], group["spread_dB"])
        rows.append(row(f"Impedance of the cochlea at {frequency} Hz, against the mean", "dB", value, limits, group))
    group = measured["place_map"]
    for frequency in measured["threshold"]["median"]:
        place = ear.line.x[matching_point(ear, frequency)] * 1e3
        wanted = mapped_place(frequency, ear.line.cochlea.length) * 1e3
        limits = (wanted - group["limit_mm"], wanted + group["limit_mm"])
        rows.append(row(f"Place of {frequency} Hz from the base", "mm", place, limits, group))
    group = measured["tuning"]
    for frequency, limits in group["limits"].items():
        rows.append(row(f"Sharpness at {frequency} Hz", "1", tuning(ear, frequency), limits, group))
    group = measured["rate_at_rest"]
    rows.append(row("Rate of the nerve without sound", "1/s", rate_at_rest(ear), group["limits"], group))
    return rows


def compare_moving(ear: Ear, measured: dict, part: str) -> list[dict]:
    """The comparisons that need a run in time. `part` is delay, onset, or fast_adaptation."""
    group = measured[part]
    if part == "delay":
        found = tone_delay(ear, list(group["limits"]), group["level_dB"])
        return [
            row(f"Delay of a quiet tone of {f} Hz", "ms", found[f], limits, group)
            for f, limits in group["limits"].items()
        ]
    if part == "fast_adaptation":
        found = fast_adaptation(ear, group["levels_dB"])
        return [
            row(f"Fast adaptation at {level} dB", "ms", value, group["limits"], group) for level, value in found.items()
        ]
    rows = []
    for name, gain in (("without amplifier", 0.0), ("amplifier set by the level", None)):
        found = pip_onset(ear, group["whole_cycles"], group["level_dB"], gain)
        rows += [
            row(f"Onset of {f} Hz, {name}", "ms", found[f], limits, group) for f, limits in group["limits"].items()
        ]
    return rows


def compare_thresholds(found: dict, measured: dict) -> list[dict]:
    """`found` has the threshold in dB SPL for each frequency."""
    group = measured["threshold"]
    rows = []
    for f, value in found.items():
        if f in group["median"] and f != group["fitted_at"]:
            half = 1.96 * group["deviation"][f]
            limits = (group["median"][f] - half, group["median"][f] + half)
            rows.append(row(f"Hearing threshold at {f} Hz", "dB SPL", value, limits, group))
    return rows
