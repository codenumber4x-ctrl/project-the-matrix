"""Sound in the open to sound at the eardrum."""

from dataclasses import dataclass

import numpy as np

from matrix.devices.values import unit


@dataclass(frozen=True)
class OuterEar:
    """A table of head, outer ear, and ear canal, for sound from the front. A 3D result can take its place."""

    frequency: list = unit("Hz")
    gain: list = unit("dB")

    def gain_at(self, frequency_Hz) -> np.ndarray:
        """In dB. Straight lines over the logarithm of frequency, and the last value beyond both ends."""
        frequency = np.maximum(np.asarray(frequency_Hz, float), 1e-9)
        return np.interp(np.log(frequency), np.log(self.frequency), self.gain)

    def to_eardrum(self, pressure_Pa: np.ndarray, step_s: float) -> np.ndarray:
        """Pressure at the eardrum over time, along the last axis.

        The table has no phase. The filter has the shortest delay that fits the gains, the minimum phase, so
        nothing arrives before its cause. That is our choice, and leaves out the travel time to the ear.
        """
        steps = pressure_Pa.shape[-1]
        size = 2 ** int(np.ceil(np.log2(2 * steps + 0.05 / step_s)))
        log_gain = self.gain_at(np.fft.rfftfreq(size, step_s)) * np.log(10) / 20
        echo = np.fft.irfft(log_gain, size)
        echo[1 : size // 2] *= 2  # folding the second half onto the first gives the minimum phase
        echo[size // 2 + 1 :] = 0
        response = np.exp(np.fft.rfft(echo))
        return np.fft.irfft(np.fft.rfft(pressure_Pa, size) * response, size)[..., :steps]


def amplitude(level_dB) -> np.ndarray:
    """Peak pressure in Pa of a tone with this level in dB SPL. 0 dB is 20 micropascal, as effective value."""
    return 20e-6 * np.sqrt(2) * 10 ** (np.asarray(level_dB, float) / 20)
