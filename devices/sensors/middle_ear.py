"""Pressure at the eardrum to movement of the stirrup, through hammer, anvil, and two joints.

The circuit of O'Connor and Puria 2008, as written out by Heslinga 2013. The eardrum is a line that delays.
Movement is positive towards the cochlea.
"""

from dataclasses import dataclass
from functools import cached_property

import numpy as np

from matrix.devices.values import unit
from matrix.errors import MatrixError


@dataclass(frozen=True)
class MiddleEar:
    eardrum_area: float = unit("m^2")
    eardrum_impedance: float = unit("Pa s/m^3")
    eardrum_delay: float = unit("s")
    malleus_mass: float = unit("kg")
    malleus_damping: float = unit("N s/m")
    malleus_stiffness: float = unit("N/m")
    lever_ratio: float = unit("1")
    malleus_incus_damping: float = unit("N s/m")
    malleus_incus_stiffness: float = unit("N/m")
    incus_mass: float = unit("kg")
    incus_stapes_damping: float = unit("N s/m")
    incus_stapes_stiffness: float = unit("N/m")
    footplate_area: float = unit("m^2")
    stapes_mass: float = unit("kg/m^4")
    stapes_ligament_damping: float = unit("Pa s/m^3")
    stapes_ligament_stiffness: float = unit("Pa/m^3")
    round_window_stiffness: float = unit("Pa/m^3")

    @cached_property
    def stapes_kg(self) -> float:
        return self.footplate_area**2 * self.stapes_mass

    @cached_property
    def stapes_damping(self) -> float:
        """N s/m"""
        return self.footplate_area**2 * self.stapes_ligament_damping

    @cached_property
    def stapes_stiffness(self) -> float:
        """N/m, of its ligament and the round window, which moves with it."""
        return self.footplate_area**2 * (self.stapes_ligament_stiffness + self.round_window_stiffness)

    def velocities(self, frequency_Hz, cochlea_impedance) -> dict[str, np.ndarray]:
        """Of malleus, incus, and stapes, in m/s for each Pa at the eardrum. The impedance is in Pa s/m^3."""
        s = 2j * np.pi * np.asarray(frequency_Hz, float)
        stapes = (
            self.stapes_kg * s + self.stapes_damping + self.stapes_stiffness / s
            + self.footplate_area**2 * cochlea_impedance
        )  # fmt: skip
        lower_joint = self.incus_stapes_damping + self.incus_stapes_stiffness / s
        after_incus = 1 / (1 / stapes + 1 / lower_joint)
        incus = self.incus_mass * s + after_incus
        upper_joint = self.malleus_incus_damping + self.malleus_incus_stiffness / s
        malleus = (
            self.malleus_mass * s + self.malleus_damping + self.malleus_stiffness / s
            + 1 / (1 / incus + 1 / upper_joint) / self.lever_ratio**2
        )  # fmt: skip
        end = malleus / self.eardrum_area**2
        flow = 1 / (end * np.cosh(s * self.eardrum_delay) + self.eardrum_impedance * np.sinh(s * self.eardrum_delay))
        v_malleus = flow / self.eardrum_area
        v_incus = v_malleus / self.lever_ratio * upper_joint / (upper_joint + incus)
        return {"malleus": v_malleus, "incus": v_incus, "stapes": v_incus * lower_joint / (lower_joint + stapes)}


class MiddleEarMotion:
    """The same circuit in time, for several sounds at once. Order of the bones: malleus, incus, stapes.

    Speeds stand half a step after the places. Damping acts on the mean of the speeds before and after a step, so half a
    step of damping adds to the masses.
    """

    def __init__(self, ear: MiddleEar, sounds: int, step_s: float):
        self.ear, self.step = ear, step_s
        self.place = np.zeros((3, sounds))  # m
        self.speed = np.zeros((3, sounds))  # m/s
        self.speed_now = np.zeros((3, sounds))  # m/s, at the last step
        self.delay = round(ear.eardrum_delay / step_s)
        if abs(self.delay * step_s / ear.eardrum_delay - 1) > 1e-9:
            raise MatrixError(
                "E-CONFIG", f"The delay of the eardrum is no whole number of steps of {step_s} s", "Change step_s"
            )
        self.waves = np.zeros((2, self.delay, sounds))  # Pa, in the eardrum: inwards, and back
        self.arriving = np.zeros(sounds)
        upper, lower = np.array([1 / ear.lever_ratio, -1, 0]), np.array([0, 1, -1])  # stretch of the joints

        def joined(on_malleus, in_upper_joint, in_lower_joint, on_stapes):
            joints = in_upper_joint * np.outer(upper, upper) + in_lower_joint * np.outer(lower, lower)
            return joints + np.diag([on_malleus, 0, on_stapes])

        self.stiffness = joined(
            ear.malleus_stiffness, ear.malleus_incus_stiffness, ear.incus_stapes_stiffness, ear.stapes_stiffness
        )
        self.damping = joined(
            ear.malleus_damping + ear.eardrum_impedance * ear.eardrum_area**2,
            ear.malleus_incus_damping, ear.incus_stapes_damping, ear.stapes_damping,
        )  # fmt: skip
        masses = np.diag([ear.malleus_mass, ear.incus_mass, ear.stapes_kg])
        self.per_force = np.linalg.inv(masses + step_s / 2 * self.damping)  # m/s^2 for each N
        self.stapes_answer = ear.footplate_area * self.per_force[:, 2]  # m/s^2 for each Pa at the base

    def free_acceleration(self, eardrum_Pa: np.ndarray, count: int) -> np.ndarray:
        """In m/s^2, without the pressure of the cochlea."""
        slot = count % self.delay
        self.arriving = self.waves[0, slot].copy()
        self.waves[0, slot] = eardrum_Pa - self.waves[1, slot]
        force = -self.stiffness @ self.place - self.damping @ self.speed
        force[0] += 2 * self.ear.eardrum_area * self.arriving
        return self.per_force @ force

    def move(self, free: np.ndarray, base_Pa: np.ndarray, count: int):
        change = self.step * (free - self.stapes_answer[:, None] * base_Pa)
        self.speed_now = self.speed + change / 2
        self.speed = self.speed + change
        self.place = self.place + self.step * self.speed
        back = self.arriving - self.ear.eardrum_impedance * self.ear.eardrum_area * self.speed_now[0]
        self.waves[1, count % self.delay] = back
