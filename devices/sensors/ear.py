"""The whole ear, from sound in the open to pulses in the hearing nerve. Each link is one file and a name in MODELS."""

from dataclasses import dataclass

import numpy as np

from matrix.devices.nerves.hearing import Nerve, pulse_rate, release
from matrix.devices.sensors.cochlea import Cochlea, Line, Motion, move
from matrix.devices.sensors.hair_cell import HairCell, bundle_movement, voltage
from matrix.devices.sensors.middle_ear import MiddleEar
from matrix.devices.sensors.outer_ear import OuterEar
from matrix.devices.values import read_values
from matrix.errors import MatrixError

# A new model of a link needs the same functions as the one beside it, and a name here.
MODELS = {
    "outer_ear": {"table": OuterEar},
    "middle_ear": {"circuit": MiddleEar},
    "cochlea": {"active line": Cochlea},
    "hair_cell": {"circuit": HairCell},
    "nerve": {"three stores": Nerve},
}


@dataclass(frozen=True)
class Ear:
    outer_ear: OuterEar
    middle_ear: MiddleEar
    line: Line
    hair_cell: HairCell
    nerve: Nerve
    step_s: float  # of the movement
    keep_every: int  # hair cell and nerve use every so many steps

    @property
    def slow_step_s(self) -> float:
        return self.step_s * self.keep_every


@dataclass(frozen=True)
class EarSignal:
    """Sounds, then times, then places."""

    motion: Motion
    voltage: np.ndarray  # V
    release: np.ndarray  # packets each second and fibre, kinds of fibre first
    rate: np.ndarray  # pulses each second and fibre, kinds of fibre first


def read_ear(settings: dict) -> Ear:
    """From the sections of examples/hearing.yaml, already read as YAML."""
    links = {}
    for link, models in MODELS.items():
        section = settings.get(link) or {}
        name = section.get("model")
        if name not in models:
            raise MatrixError("E-CONFIG", f"{link}.model: {name} is unknown", f"Choose one of {', '.join(models)}")
        links[link] = read_values(models[name], section.get("values"), settings["sources"], link)
    numbers = settings["solver"]
    line = Line(links.pop("cochlea"), numbers["points"])
    keep = round(numbers["slow_step_s"] / numbers["step_s"])
    return Ear(line=line, **links, step_s=numbers["step_s"], keep_every=keep)


def hair_cells_and_nerve(ear: Ear, shear_speed: np.ndarray) -> tuple[np.ndarray, np.ndarray, np.ndarray]:
    """Voltage, release, and rate, for shear speed over sounds, times, and places."""
    sounds, times, places = shear_speed.shape
    cells = shear_speed.transpose(0, 2, 1).reshape(-1, times)
    volts = voltage(ear.hair_cell, bundle_movement(ear.hair_cell, cells), ear.slow_step_s)
    rest = ear.hair_cell.steady_voltage()

    def shaped(values):
        return values.reshape(sounds, places, times).transpose(0, 2, 1)

    released = [release(ear.nerve, kind, volts, rest, ear.slow_step_s)[0] for kind in range(len(ear.nerve.fibres))]
    rates = [shaped(pulse_rate(ear.nerve, packets, ear.slow_step_s)) for packets in released]
    return shaped(volts), np.array([shaped(packets) for packets in released]), np.array(rates)


def ear_signal(pressure_Pa: np.ndarray, ear: Ear, places=None) -> EarSignal:
    """Sound pressure in the open, one sound in each row, at steps of `ear.step_s`, to the signal of the nerve.

    `places` are numbers of points along the cochlea, else all.
    """
    at_eardrum = ear.outer_ear.to_eardrum(np.atleast_2d(pressure_Pa), ear.step_s)
    motion = move(ear.middle_ear, ear.line, at_eardrum, ear.step_s, places, ear.keep_every)
    return EarSignal(motion, *hair_cells_and_nerve(ear, motion.shear_speed))


def tone(frequency_Hz: float, amplitude_Pa, step_s: float, length_s: float, rise_s: float) -> np.ndarray:
    """A sine that grows over `rise_s` as half a cosine, one row for each amplitude."""
    times = np.arange(round(length_s / step_s)) * step_s
    growing = 0.5 - 0.5 * np.cos(np.pi * np.minimum(times / rise_s, 1))
    return np.atleast_1d(amplitude_Pa)[:, None] * growing * np.sin(2 * np.pi * frequency_Hz * times)
