"""Human hearing, from sound in the open to pulses in the nerve, compared with measurements in people.

pixi run matrix-python examples/hearing.py TARGET_FOLDER [SETTINGS.yaml] [CORES]

Takes under a minute on two cores. The folder gets tables, pictures, both settings files, and summary.json. Comparisons
that fail are marked FAIL and stay in the list. The models are in devices/sensors and devices/nerves. If the shapes of
the ear are there, the numbers from them are private, see docs/decisions/0026.
"""

import csv
import json
import os
import shutil
import sys
import time
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

os.environ.setdefault("OPENBLAS_NUM_THREADS", "1")  # one job per core is faster
sys.path.insert(0, str(Path(__file__).parent))

import hearing_checks as checks  # noqa: E402
import numpy as np  # noqa: E402
import yaml  # noqa: E402
from charts import Chart, save  # noqa: E402

from matrix.devices.nerves.hearing import pulses  # noqa: E402
from matrix.devices.sensors.cochlea import move  # noqa: E402
from matrix.devices.sensors.ear import ear_signal, read_ear, tone  # noqa: E402
from matrix.devices.sensors.hair_cell import bundle_movement  # noqa: E402
from matrix.devices.sensors.outer_ear import amplitude  # noqa: E402

MOVING = ("delay", "onset", "fast_adaptation")
WAVES_HZ = [250, 500, 1000, 2000, 4000, 8000]
HERTZ = [125, 250, 500, 1000, 2000, 4000, 8000]


def run_tone(settings: dict, frequency: float) -> dict:
    """One tone at all levels: a row for each level, and signals for the pictures."""
    ear, sound, wanted = read_ear(settings), settings["sound"], settings["outputs"]
    levels = sound["levels_dB"]
    pressure = tone(frequency, amplitude(levels), ear.step_s, sound["length_s"], sound["rise_s"])
    pictured = frequency == wanted["picture_Hz"]
    along = np.linspace(0, len(ear.line.x) - 1, wanted["places"] if pictured else 0).round().astype(int)
    signal = ear_signal(pressure, ear, [checks.matching_point(ear, frequency), *along])

    step = ear.slow_step_s
    first, last = (round(t / step) for t in wanted["rate_window_s"])
    volts, rates = signal.voltage[:, :, 0], signal.rate[:, :, :, 0]
    bundle = bundle_movement(ear.hair_cell, signal.motion.shear_speed[:, :, 0])
    half = volts.shape[1] // 2
    rest = ear.hair_cell.steady_voltage()

    def size(values):
        return np.abs(checks.swing(values[:, half:], frequency, step))

    means = rates[:, :, first:last].mean(axis=2)
    locked = size(rates[0]) / 2 / rates[0][:, half:].mean(axis=1)
    columns = {
        "frequency_Hz": np.full(len(levels), frequency),
        "level_dB": levels,
        "level_at_eardrum_dB": levels + ear.outer_ear.gain_at(frequency),
        "stirrup_um_per_s": size(signal.motion.stapes_speed) * 1e6,
        "place_mm": np.full(len(levels), signal.motion.x[0] * 1e3),
        "partition_nm": size(signal.motion.partition[:, :, 0]) * 1e9,
        "shear_nm": size(signal.motion.shear[:, :, 0]) * 1e9,
        "hair_bundle_nm": size(bundle) * 1e9,
        "voltage_swing_mV": size(volts) * 1e3,
        "voltage_shift_mV": (volts[:, half:].mean(axis=1) - rest) * 1e3,
        "rate_high_per_s": means[0], "rate_medium_per_s": means[1], "rate_low_per_s": means[2],
        "phase_locking_high": locked,
    }  # fmt: skip
    rows = [dict(zip(columns, map(float, row), strict=True)) for row in zip(*columns.values(), strict=True)]
    drawn = levels.index(wanted["picture_dB"])
    result = {
        "rows": rows,
        "threshold_dB": checks.threshold(levels, means[0] - rates[0, 0, 0], wanted["threshold_gain"]),
        "voltage_mV": volts[drawn] * 1e3,
    }
    if pictured:
        result["rate_along"] = signal.rate[0, :, first:last, 1:].mean(axis=1)
        result["pulses"] = draw_pulses(ear, signal.release[:, drawn, :, 1:], settings["solver"]["seed"])
    return result


def draw_pulses(ear, release: np.ndarray, seed: int) -> np.ndarray:
    """Rows of place number, kind of fibre, fibre, and time in s, drawn at random from the release at each place."""
    chance, found = np.random.default_rng(seed), []
    for kind, fibres in enumerate(ear.nerve.fibres):
        each = np.repeat(release[kind].T, fibres, axis=0)
        fibre, slot = np.nonzero(pulses(ear.nerve, each, ear.slow_step_s, chance))
        found.append(
            np.stack([fibre // fibres, np.full(len(fibre), kind), fibre % fibres, slot * ear.slow_step_s], axis=1)
        )
    return np.concatenate(found)


def run_waves(settings: dict) -> dict:
    """The movement of the whole cochlea at one level: the largest at each place, and how it looks at one moment."""
    ear, level = read_ear(settings), settings["outputs"]["picture_dB"]
    sounds = np.concatenate([tone(f, amplitude(level), ear.step_s, 0.04, 0.0025) for f in WAVES_HZ])
    heard = ear.outer_ear.to_eardrum(sounds, ear.step_s)
    motion = move(ear.middle_ear, ear.line, heard, ear.step_s, keep_every=10)
    late = motion.partition[:, motion.partition.shape[1] // 2 :]
    return {"x_mm": motion.x * 1e3, "largest_nm": np.abs(late).max(axis=1) * 1e9, "moment_nm": late[:, -1] * 1e9}


def run_job(settings: dict, measured: dict, name):
    if name == "waves":
        return run_waves(settings)
    if name in MOVING:
        return checks.compare_moving(read_ear(settings), measured, name)
    return run_tone(settings, name)


def compare_shapes(settings: dict) -> dict:
    """Sizes in the circuit beside the same sizes in the atlas. They are not used."""
    wanted = settings["shapes"]
    folder = Path(os.path.expandvars(wanted["folder"]))
    if not (folder / "parts.json").is_file():
        return {"remark": "The shapes are not here. All values are published ones, as in every run. "
                          "Get them with packaging/anatomy/fetch_ear.sh"}  # fmt: skip
    import measure_ear

    measure_ear.EAR, side = folder, wanted["side"]
    parts = json.loads((folder / "parts.json").read_text("utf-8"))["parts"]
    mirror = np.array([1 if side == "right" else -1, 1, 1])
    marks = {name: np.array(place) * 1e3 * mirror for part in parts for name, place in part["marks"].items()}
    drum, umbo = measure_ear.eardrum(measure_ear.Part("tympanic-membrane", side))
    sizes = drum | measure_ear.small_bones(side, marks, umbo)
    circuit = settings["middle_ear"]["values"]
    found = {
        name: {"used": circuit[name][0], "atlas": float(sizes[label] * factor), "unit": str(circuit[name][1])}
        for name, (label, factor) in wanted["compare"].items()
    }
    return {
        "remark": "Private, non-commercial. Compared only, because the values of the circuit belong together"
    } | found


def write_table(path: Path, rows: list[dict]):
    with path.open("w", newline="", encoding="utf-8") as file:
        table = csv.DictWriter(file, rows[0])
        table.writeheader()
        table.writerows({k: f"{v:.6g}" if isinstance(v, float) else v for k, v in row.items()} for row in rows)


def draw_waves(folder: Path, waves: dict, level: int):
    x, largest = waves["x_mm"], waves["largest_nm"]
    ticks = [0, 5, 10, 15, 20, 25, 30, 35]
    envelope = Chart("Wave along the cochlea", f"Largest movement of the partition, tones of {level} dB SPL",
                     "Distance from the base, mm", "dB, 0 dB is 1 nm", ticks, [-60, -40, -20, 0, 20, 40])  # fmt: skip
    for number, (f, y) in enumerate(zip(WAVES_HZ, largest, strict=True)):
        size = checks.decibel(np.maximum(y, 1e-3))
        envelope.line(x, size, number)
        px, py = envelope.place(x[size.argmax()], size.max())
        envelope.label(px - 18, py - 7, f"{f} Hz")
    row = WAVES_HZ.index(1000)
    side = float(np.ceil(largest[row].max() / 10) * 10)
    moment = Chart("The wave of 1000 Hz at one moment", "Shaded: as far as each place ever moves", "Distance from the base, mm",
                   "Movement, nm", ticks, np.linspace(-side, side, 5).tolist())  # fmt: skip
    moment.band(x, -largest[row], largest[row])
    moment.line(x, waves["moment_nm"][row], 2)
    save(folder / "wave.svg", envelope, moment)


def draw_place_map(folder: Path, ear, frequencies: list):
    chart = Chart("Which place answers to which tone", "Place that a quiet tone moves most", "Frequency, Hz",
                  "Distance from the base, mm", HERTZ, [0, 5, 10, 15, 20, 25, 30, 35], x_log=True)  # fmt: skip
    fine = np.geomspace(HERTZ[0], HERTZ[-1], 100)
    chart.line(fine, checks.mapped_place(fine, ear.line.cochlea.length) * 1e3, 1)
    places = [float(ear.line.x[checks.matching_point(ear, f)] * 1e3) for f in frequencies]
    chart.points(frequencies, places, 0, [f"{f} Hz: {x:.1f} mm" for f, x in zip(frequencies, places, strict=True)])
    chart.key((0, "Model"), (1, "Map of Greenwood 1990"))
    save(folder / "place-map.svg", chart)


def draw_middle_ear(folder: Path, ear, measured: dict):
    group, fine = measured["stapes_velocity"], np.geomspace(125, 8000, 150)
    speed = Chart("Gain of the middle ear", "Speed of the stirrup for 1 Pa at the eardrum", "Frequency, Hz",
                  "dB, 0 dB is 1 um/s for each Pa", HERTZ, [0, 10, 20, 30, 40, 50, 60], x_log=True)  # fmt: skip
    speed.line(fine, checks.decibel(checks.stapes_velocity(ear, fine) / 1e-6), 0)
    f = list(group["limits"])
    speed.band(f, *zip(*group["limits"].values(), strict=True))
    speed.points(f, list(group["mean"].values()), 1, [f"{hz} Hz: {y} dB" for hz, y in group["mean"].items()])
    speed.key((0, "Model"), (1, "Mean of 366 ears"), ("band", "95 % of ears"))
    pressure = Chart("Pressure across the partition", "At the base, for the pressure at the eardrum", "Frequency, Hz", "dB",
                     HERTZ, [-10, 0, 10, 20, 30], x_log=True)  # fmt: skip
    pressure.line(fine, checks.decibel(checks.partition_pressure(ear, fine)), 0)
    save(folder / "middle-ear.svg", speed, pressure)


def draw_voltage(folder: Path, found: dict, step: float, level: int):
    charts = []
    for f in (250, 1000, 4000):
        if f in found:
            volts = found[f]["voltage_mV"][: round(0.02 / step)]
            chart = Chart(f"Voltage of an inner hair cell, {f} Hz", f"At the place of the tone, {level} dB SPL", "Time, ms",
                          "mV", [0, 5, 10, 15, 20], [-80, -70, -60, -50, -40, -30, -20])  # fmt: skip
            chart.line(np.arange(len(volts)) * step * 1e3, volts, 0)
            charts.append(chart)
    sizes = Chart("Voltage against level, 1000 Hz", "At the place of the tone", "Level in the open, dB SPL", "mV",
                  [0, 20, 40, 60, 80, 100], [-5, 0, 5, 10, 15, 20])  # fmt: skip
    rows = [row for row in found[1000]["rows"] if row["level_dB"] >= 0] if 1000 in found else []
    if rows:
        for number, (column, name) in enumerate((("voltage_swing_mV", "Swing"), ("voltage_shift_mV", "Shift of mean"))):
            sizes.line([row["level_dB"] for row in rows], [row[column] for row in rows], number, name)
        charts.append(sizes)
    save(folder / "receptor-potential.svg", *charts)


def draw_nerve(folder: Path, settings: dict, found: dict, length_mm: float):
    wanted, levels = settings["outputs"], settings["sound"]["levels_dB"]
    f, level = wanted["picture_Hz"], wanted["picture_dB"]
    places = np.linspace(0, length_mm, wanted["places"])
    drawn = found[f]["pulses"]
    fibres = settings["nerve"]["values"]["fibres"][0]
    before = np.cumsum([0, *fibres[:-1]])
    offset = (before[drawn[:, 1].astype(int)] + drawn[:, 2] + 0.5) / sum(fibres) - 0.5
    raster = Chart("Pulses in the hearing nerve", f"{f} Hz, {level} dB SPL, {sum(fibres)} fibres at each of {len(places)} places",
                   "Time, ms", "Distance from the base, mm", [0, 10, 20, 30, 40, 50, 60], [0, 5, 10, 15, 20, 25, 30, 35])  # fmt: skip
    y = np.clip(places[drawn[:, 0].astype(int)] + offset * places[1], 0, length_mm)
    raster.dots(drawn[:, 3] * 1e3, y, 0)
    along = Chart("Rate along the cochlea", f"{f} Hz, fibres with a high rate at rest", "Distance from the base, mm",
                  "Pulses each second", [0, 5, 10, 15, 20, 25, 30, 35], [0, 50, 100, 150, 200, 250, 300])  # fmt: skip
    shown = [x for x in (20, 40, 60, 80) if x in levels]
    for number, x in enumerate(shown):
        along.line(places, found[f]["rate_along"][levels.index(x)], number)
    along.key(*((number, f"{x} dB") for number, x in enumerate(shown)))
    grow = Chart("Rate against level", f"{f} Hz, at its place", "Level in the open, dB SPL", "Pulses each second",
                 [0, 20, 40, 60, 80, 100], [0, 50, 100, 150, 200, 250, 300])  # fmt: skip
    rows = [row for row in found[f]["rows"] if row["level_dB"] >= 0]
    for number, kind in enumerate(("high", "medium", "low")):
        grow.line(
            [row["level_dB"] for row in rows], [row[f"rate_{kind}_per_s"] for row in rows], number, f"{kind} at rest"
        )
    save(folder / "nerve.svg", raster, along, grow)


def draw_threshold(folder: Path, thresholds: dict, measured: dict):
    group = measured["threshold"]
    chart = Chart("Quietest tone that is heard", "Sound from the front. The model was fitted at 1000 Hz only", "Frequency, Hz",
                  "dB SPL", HERTZ, [-20, -10, 0, 10, 20, 30, 40], x_log=True)  # fmt: skip
    f, median = list(group["median"]), np.array(list(group["median"].values()))
    half = 1.96 * np.array(list(group["deviation"].values()))
    chart.band(f, median - half, median + half)
    chart.line(f, median, 1)
    chart.points(
        list(thresholds), list(thresholds.values()), 0, [f"{hz} Hz: {x:.1f} dB" for hz, x in thresholds.items()]
    )
    chart.key((0, "Model"), (1, "Median of people, ISO 389-7"), ("band", "95 % of people"))
    save(folder / "threshold.svg", chart)


def main(folder: Path, settings_file: Path, cores: int) -> dict:
    start = time.monotonic()
    settings = yaml.safe_load(settings_file.read_text("utf-8"))
    measured_file = settings_file.parent / settings["outputs"]["measured"]
    measured = yaml.safe_load(measured_file.read_text("utf-8"))
    ear, frequencies = read_ear(settings), settings["sound"]["frequencies_Hz"]
    folder.mkdir(parents=True)
    for file in (settings_file, measured_file):
        shutil.copy(file, folder)

    with ProcessPoolExecutor(cores) as pool:
        names = ["fast_adaptation", *frequencies, "waves", "delay", "onset"]
        jobs = {name: pool.submit(run_job, settings, measured, name) for name in names}
        shapes = compare_shapes(settings)
        found = {name: job.result() for name, job in jobs.items()}

    tones = {f: found[f] for f in frequencies}
    thresholds = {f: result["threshold_dB"] for f, result in tones.items()}
    compared = checks.compare_quiet(ear, measured)
    for name in MOVING:
        compared += found[name]
    compared += checks.compare_thresholds(thresholds, measured)
    write_table(folder / "tones.csv", [row for result in tones.values() for row in result["rows"]])
    write_table(folder / "comparison.csv", compared)
    level = settings["outputs"]["picture_dB"]
    draw_waves(folder, found["waves"], level)
    draw_place_map(folder, ear, frequencies)
    draw_middle_ear(folder, ear, measured)
    draw_voltage(folder, tones, ear.slow_step_s, level)
    draw_threshold(folder, thresholds, measured)
    if settings["outputs"]["picture_Hz"] in tones:
        draw_nerve(folder, settings, tones, ear.line.cochlea.length * 1e3)
        names = ("place", "kind", "fibre", "time_s")
        drawn = tones[settings["outputs"]["picture_Hz"]]["pulses"].tolist()
        write_table(folder / "pulses.csv", [dict(zip(names, row, strict=True)) for row in drawn])

    failed = [row for row in compared if not row["passes"]]
    summary = {
        "test_case": settings["test_case"],
        "seconds": round(time.monotonic() - start, 1),
        "compared": len(compared), "failed": len(failed), "failures": [row["what"] for row in failed],
        "threshold_dB": {str(f): round(x, 2) for f, x in thresholds.items()},
        "shapes": shapes,
        "remarks": [
            "Links 1 to 3 stand on human data. Hair cell and nerve stand on animals and on fits by their authors.",
            "Two values are fitted: the delay of the eardrum and the gain of the hair bundle.",
            "Above about 45 dB at the eardrum, the movement of the hair bundle is not realistic. Only the voltage counts there.",
        ],
        "comparison": compared,
    }  # fmt: skip
    (folder / "summary.json").write_text(json.dumps(summary, indent=1), "utf-8")
    for row in compared:
        mark = "ok  " if row["passes"] else "FAIL"
        print(f"{mark} {row['what']:58}{row['value']:9.3g}  limits {row['low']:.3g} to {row['high']:.3g} {row['unit']}")
    print(
        f"{len(failed)} of {len(compared)} comparisons fail. {shapes['remark']}. {summary['seconds']} s, results in {folder}"
    )
    return summary


if __name__ == "__main__":
    if len(sys.argv) < 2:
        raise SystemExit(__doc__)
    main(Path(sys.argv[1]), Path(sys.argv[2]) if len(sys.argv) > 2 else Path(__file__).with_name("hearing.yaml"),
         int(sys.argv[3]) if len(sys.argv) > 3 else 2)  # fmt: skip
