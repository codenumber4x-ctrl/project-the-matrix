"""Movement of the stirrup to movement along the cochlea, with the amplifier of the outer hair cells.

The model of Neely and Rasetshwane 2017, https://pmc.ncbi.nlm.nih.gov/articles/PMC6578578/. Fluid flows along one line.
At each place, two masses stand for the partition and for the membrane above it. The shear between them bends the
hair bundles. Places are measured from the base. A movement is positive towards the scala tympani.
"""

from dataclasses import dataclass

import numpy as np

from matrix.devices.sensors.middle_ear import MiddleEar, MiddleEarMotion
from matrix.devices.values import unit


@dataclass(frozen=True)
class Cochlea:
    """A pair [a, b] stands for a exp(b X), where X = x (1 + (bend x)^6) and x is the distance from the base."""

    length: float = unit("m")
    fluid_density: float = unit("kg/m^3")
    duct_area: float = unit("m^2")
    duct_height: list = unit("m, 1/m")  # the only pair that uses x instead of X
    moving_share: float = unit("1")
    bend: float = unit("1/m")
    partition_mass: list = unit("kg/m^2, 1/m")
    partition_damping: list = unit("N s/m^3, 1/m")
    partition_stiffness: list = unit("N/m^3, 1/m")
    upper_mass: list = unit("kg/m^2, 1/m")
    upper_damping: list = unit("N s/m^3, 1/m")
    upper_stiffness: list = unit("N/m^3, 1/m")
    shear_damping: list = unit("N s/m^3, 1/m")
    shear_stiffness: list = unit("N/m^3, 1/m")
    amplifier_stiffness: list = unit("N/m^3, 1/m")
    amplifier_slope: float = unit("1")
    amplifier_limit: float = unit("m")


class Line:
    """The values of a cochlea at evenly spaced places."""

    def __init__(self, cochlea: Cochlea, points: int):
        self.cochlea = cochlea
        self.x = np.linspace(0, cochlea.length, points)
        self.dx = self.x[1]
        bent = self.x * (1 + (cochlea.bend * self.x) ** 6)

        def along(pair, place=bent):
            return pair[0] * np.exp(pair[1] * place)

        self.m1, self.c1, self.k1 = map(
            along, (cochlea.partition_mass, cochlea.partition_damping, cochlea.partition_stiffness)
        )
        self.m2, self.c2, self.k2 = map(along, (cochlea.upper_mass, cochlea.upper_damping, cochlea.upper_stiffness))
        self.c3, self.k3 = map(along, (cochlea.shear_damping, cochlea.shear_stiffness))
        self.k4 = along(cochlea.amplifier_stiffness)
        self.fluid = 2 * cochlea.fluid_density * cochlea.moving_share / along(cochlea.duct_height, self.x)  # kg/m^4

    def gain(self, shear_m: np.ndarray) -> np.ndarray:
        """Share of the full amplifier. It falls slowly where the shear passes the limit."""
        beyond = np.maximum(np.abs(shear_m) / self.cochlea.amplifier_limit, 1)
        return 1 / (1 + self.cochlea.amplifier_slope * np.log(beyond))


@dataclass(frozen=True)
class Wave:
    """Swing at each frequency (rows) and place (columns), for a flow of 1 m^3/s at the base."""

    pressure: np.ndarray  # Pa
    partition: np.ndarray  # m/s
    shear: np.ndarray  # m/s

    @property
    def impedance(self) -> np.ndarray:
        """Of the whole cochlea, in Pa s/m^3."""
        return self.pressure[:, 0]


def solve_tones(line: Line, frequency_Hz, gain=1.0) -> Wave:
    """Steady tones with a fixed share of the amplifier, a number or one for each place.

    p'' = fluid s v / share, p' = -2 density s flow / area at the base, and p = 0 at the apex.
    """
    s = 2j * np.pi * np.atleast_1d(np.asarray(frequency_Hz, float))[:, None]
    upper = line.m2 * s + line.c2 + line.k2 / s
    shear_part = upper / (upper + line.c3 + line.k3 / s)
    partition = line.m1 * s + line.c1 + line.k1 / s + (line.c3 + (line.k3 - gain * line.k4) / s) * shear_part
    middle = -(2 + line.fluid * s / partition * line.dx**2)
    slope = -2 * line.cochlea.fluid_density * s[:, 0] / line.cochlea.duct_area
    p = solve_line(middle, 2 * line.dx * slope)
    velocity = p / partition
    return Wave(p, velocity, velocity * shear_part)


def solve_line(middle: np.ndarray, first: np.ndarray) -> np.ndarray:
    """p[n-1] + middle[n] p[n] + p[n+1] = 0, where the first row is 2 p[1] + middle[0] p[0] = first. The last p is 0."""
    points = middle.shape[1]
    ratio = np.zeros_like(middle)  # p[n] = -ratio[n] p[n-1], found from the apex
    for n in range(points - 2, 0, -1):
        ratio[:, n] = 1 / (middle[:, n] - ratio[:, n + 1])
    p = np.zeros_like(middle)
    p[:, 0] = first / (middle[:, 0] - 2 * ratio[:, 1])
    for n in range(1, points - 1):
        p[:, n] = -ratio[:, n] * p[:, n - 1]
    return p


class Fluid:
    """Pressure along the line from the forces on it, at one moment. The fluid cannot be squeezed.

    p'' = q (p - forces), q = fluid / mass. The stirrup pushes at the base. The matrix never changes. Its inverse
    is a product of two known curves, so two running sums give the answer.
    """

    def __init__(self, line: Line, mass: np.ndarray, footplate_area: float, stapes_answer: float):
        """`mass` in kg/m^2 at each point, `stapes_answer` in m/s^2 for each Pa at the base."""
        q = line.fluid / mass * line.dx**2
        self.from_stapes = -2 * line.dx * line.cochlea.fluid_density * footplate_area / line.cochlea.duct_area
        middle = -(2 + q)
        middle[0] = middle[0] / 2 + self.from_stapes * stapes_answer
        self.middle = middle[:-1]
        self.weight = -q[:-1]
        self.weight[0] /= 2
        rising, falling = np.ones(len(q) - 1), np.ones(len(q) - 1)
        rising[1] = -middle[0]
        for n in range(2, len(rising)):
            rising[n] = -middle[n - 1] * rising[n - 1] - rising[n - 2]
        falling[-2] = -middle[len(falling) - 1]
        for n in range(len(falling) - 3, -1, -1):
            falling[n] = -middle[n + 1] * falling[n + 1] - falling[n + 2]
        self.rising = rising
        self.falling = falling / (rising[0] * falling[1] - rising[1] * falling[0])

    def pressure(self, forces: np.ndarray, stapes_free: np.ndarray) -> np.ndarray:
        """In Pa, from forces in Pa and the acceleration in m/s^2 that the stirrup would have without the fluid."""
        right = forces[:, :-1] * self.weight
        right[:, 0] += self.from_stapes * stapes_free
        p = np.zeros_like(forces)
        up_to_here = np.cumsum(right * self.rising, axis=1)
        beyond = right * self.falling
        beyond = np.cumsum(beyond[:, ::-1], axis=1)[:, ::-1]
        p[:, :-1] = self.falling * up_to_here
        p[:, :-2] += self.rising[:-1] * beyond[:, 1:]
        return p


@dataclass(frozen=True)
class Motion:
    """Movement over time: sounds, then times, then places."""

    step_s: float  # between the kept times
    x: np.ndarray  # m, the kept places
    partition: np.ndarray  # m
    shear: np.ndarray  # m
    shear_speed: np.ndarray  # m/s
    stapes_speed: np.ndarray  # m/s, sounds and times
    base_pressure: np.ndarray  # Pa, sounds and times


def move(middle_ear: MiddleEar, line: Line, eardrum_Pa: np.ndarray, step_s: float, places=None, keep_every: int = 1,
         gain: float | None = None) -> Motion:  # fmt: skip
    """Middle ear and cochlea together, for several sounds (rows) at once, starting at rest.

    `gain` fixes the amplifier at a share. Without it, the shear sets it at each place and time. `places` are
    numbers of points to keep. The leapfrog method: speeds stand half a step after places. Damping acts on the mean of
    the speeds before and after a step, so half a step of damping adds to the masses. The error falls with the square of
    the step.
    """
    sounds, steps = eardrum_Pa.shape
    places = np.arange(len(line.x)) if places is None else np.asarray(places)
    bones, half = MiddleEarMotion(middle_ear, sounds, step_s), step_s / 2
    mass2 = line.m2 + half * (line.c2 + line.c3)
    passed_on = half * line.c3 / mass2
    mass1 = line.m1 + half * (line.c1 + line.c3) - half * line.c3 * passed_on
    fluid = Fluid(line, mass1, middle_ear.footplate_area, bones.stapes_answer[2])
    y1, y2, v1, v2 = np.zeros((4, sounds, len(line.x)))
    kept = np.zeros((3, sounds, -(-steps // keep_every), len(places)))
    ends = np.zeros((2, sounds, kept.shape[2]))
    for count in range(steps):
        shear = y1 - y2
        share = line.gain(shear) if gain is None else gain
        between = line.c3 * (v1 - v2) + line.k3 * shear
        on_upper = between - line.c2 * v2 - line.k2 * y2
        holding = line.c1 * v1 + line.k1 * y1 + between - share * line.k4 * shear - passed_on * on_upper
        free = bones.free_acceleration(eardrum_Pa[:, count], count)
        p = fluid.pressure(holding, free[2])
        change1 = step_s / mass1 * (p - holding)
        change2 = step_s / mass2 * on_upper + passed_on * change1
        bones.move(free, p[:, 0], count)
        if count % keep_every == 0:
            slot = count // keep_every
            speed = v1[:, places] - v2[:, places] + (change1[:, places] - change2[:, places]) / 2
            kept[:, :, slot] = y1[:, places], shear[:, places], speed
            ends[:, :, slot] = bones.speed_now[2], p[:, 0]
        v1, v2 = v1 + change1, v2 + change2
        y1, y2 = y1 + step_s * v1, y2 + step_s * v2
    return Motion(step_s * keep_every, line.x[places], *kept, *ends)
