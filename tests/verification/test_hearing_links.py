"""Each link of the ear model alone, against an exact or independent answer. Limits were set before the first run."""

import dataclasses
import sys
from pathlib import Path

import numpy as np
import pytest
import yaml
from matrix.devices.nerves.hearing import pulse_rate, pulses, release, steady_rate
from matrix.devices.sensors.cochlea import Fluid, Line, move, solve_tones
from matrix.devices.sensors.ear import ear_signal, hair_cells_and_nerve, read_ear, tone
from matrix.devices.sensors.hair_cell import voltage
from matrix.devices.sensors.outer_ear import amplitude
from matrix.errors import MatrixError

EXAMPLES = Path(__file__).resolve().parents[2] / "examples"
sys.path.insert(0, str(EXAMPLES))

import hearing_checks as checks  # noqa: E402


def settings() -> dict:
    return yaml.safe_load((EXAMPLES / "hearing.yaml").read_text("utf-8"))


@pytest.fixture(scope="module")
def ear():
    return read_ear(settings())


@pytest.fixture(scope="module")
def fine(ear):
    """The same cochlea with 3501 points, as its authors used."""
    return dataclasses.replace(ear, line=Line(ear.line.cochlea, 3501))


# Settings


@pytest.mark.parametrize("entry, words", [
    ([6.0e-5, "mm^2", "heslinga"], "The unit is mm"), ([6.0e-5, "m^2", "nobody"], "not in the list"),
    (["6.0e-5x", "m^2", "heslinga"], "not a number"), (6.0e-5, "incomplete"),
    ([float("nan"), "m^2", "heslinga"], "not a number"),
])  # fmt: skip
def test_a_wrong_value_stops_the_run(entry, words):
    wrong = settings()
    wrong["middle_ear"]["values"]["eardrum_area"] = entry
    with pytest.raises(MatrixError, match=words):
        read_ear(wrong)


def test_a_wrong_name_stops_the_run():
    wrong = settings()
    wrong["cochlea"]["values"]["lenght"] = [0.035, "m", "neely"]
    with pytest.raises(MatrixError, match="lenght"):
        read_ear(wrong)
    wrong = settings()
    wrong["cochlea"]["model"] = "passive"
    with pytest.raises(MatrixError, match="active line"):
        read_ear(wrong)


# 1. Outer ear


@pytest.mark.parametrize("frequency, gain", [(125, 0.0), (1000, 3.5), (2500, 18.5), (8000, 2.0)])
def test_a_steady_tone_gets_the_gain_of_the_table(ear, frequency, gain):
    sound = tone(frequency, 1.0, ear.step_s, 0.08, 0.005)
    late = ear.outer_ear.to_eardrum(sound, ear.step_s)[:, sound.shape[1] // 2 :]
    assert checks.decibel(checks.swing(late, frequency, ear.step_s))[0] == pytest.approx(gain, abs=0.05)


def test_nothing_reaches_the_eardrum_before_the_sound(ear):
    click = np.zeros((1, 8000))
    click[0, 4000] = 1
    heard = ear.outer_ear.to_eardrum(click, ear.step_s)[0]
    assert np.abs(heard[:3999]).max() < 1e-3 * np.abs(heard).max()


# 2. Middle ear


def bones(ear, frequency, load):
    """The equations over time, written as one matrix for one tone: malleus, incus, stapes, and the end of the line."""
    m, s = ear.middle_ear, 2j * np.pi * frequency
    up = m.malleus_incus_damping + m.malleus_incus_stiffness / s
    low = m.incus_stapes_damping + m.incus_stapes_stiffness / s
    area, foot, n, line = m.eardrum_area, m.footplate_area**2, m.lever_ratio, m.eardrum_impedance
    late = np.exp(-s * m.eardrum_delay)
    stapes = foot * (
        m.stapes_mass * s
        + m.stapes_ligament_damping
        + (m.stapes_ligament_stiffness + m.round_window_stiffness) / s
        + load
    )
    matrix = np.array([
        [m.malleus_mass * s + m.malleus_damping + m.malleus_stiffness / s + up / n**2, -up / n, 0, -area],
        [-up / n, m.incus_mass * s + up + low, -low, 0],
        [0, -low, stapes + low, 0],
        # behind = 2 arriving - Z A v, arriving = late (1 - late (arriving - Z A v))
        [line * area * (1 - 2 * late**2 / (1 + late**2)), 0, 0, 1],
    ])  # fmt: skip
    return np.linalg.solve(matrix, [0, 0, 0, 2 * late / (1 + late**2)])


@pytest.mark.parametrize("frequency", [125.0, 900.0, 4000.0, 8000.0])
def test_middle_ear_agrees_with_its_equations_and_loses_no_power(ear, frequency):
    load, m = 1.99e10 + 3e9j, ear.middle_ear
    malleus, incus, stapes, behind = bones(ear, frequency, load)
    found = m.velocities(frequency, load)
    np.testing.assert_allclose([found["malleus"], found["incus"], found["stapes"]], [malleus, incus, stapes], rtol=1e-9)
    # Power that passes the drum = power lost in the parts, and given to the cochlea.
    lost = (
        m.malleus_damping * abs(malleus) ** 2 + m.malleus_incus_damping * abs(malleus / m.lever_ratio - incus) ** 2
        + m.incus_stapes_damping * abs(incus - stapes) ** 2
        + m.footplate_area**2 * (m.stapes_ligament_damping + load.real) * abs(stapes) ** 2
    )  # fmt: skip
    assert (behind * m.eardrum_area * np.conj(malleus)).real == pytest.approx(lost, rel=1e-9)


def test_middle_ear_with_a_plain_resistor_is_as_far_from_the_measured_means_as_before(ear):
    means = yaml.safe_load((EXAMPLES / "hearing-measured.yaml").read_text("utf-8"))["stapes_velocity"]["mean"]
    speeds = checks.decibel(ear.middle_ear.velocities(list(means), 1.99e10)["stapes"] / 1e-6)
    assert np.sqrt(np.mean((speeds - np.array(list(means.values()))) ** 2)) == pytest.approx(1.60, abs=0.02)


# 3. Cochlea


def test_wave_in_an_even_cochlea_is_exact(ear):
    """With the same values everywhere, p = sinh(k (L - x)) / cosh(k L), scaled by the slope at the base."""
    even = {field: [getattr(ear.line.cochlea, field)[0], 0.0] for field in (
        "duct_height", "partition_mass", "partition_damping", "partition_stiffness", "upper_mass", "upper_damping",
        "upper_stiffness", "shear_damping", "shear_stiffness", "amplifier_stiffness")}  # fmt: skip
    cochlea = dataclasses.replace(ear.line.cochlea, **even)
    misses = []
    for points in (351, 701):
        line = Line(cochlea, points)
        s = 2j * np.pi * 6000.0
        upper = line.m2[0] * s + line.c2[0] + line.k2[0] / s
        shear = line.c3[0] + line.k3[0] / s
        partition = line.m1[0] * s + line.c1[0] + line.k1[0] / s + (shear - line.k4[0] / s) * upper / (upper + shear)
        k = np.sqrt(line.fluid[0] * s / partition)
        slope = -2 * cochlea.fluid_density * s / cochlea.duct_area
        exact = -slope * np.sinh(k * (cochlea.length - line.x)) / (k * np.cosh(k * cochlea.length))
        found = solve_tones(line, 6000.0).pressure[0]
        misses.append(np.abs(found - exact).max() / np.abs(exact).max())
    assert misses[1] < 1e-3
    assert misses[0] / misses[1] == pytest.approx(4, abs=0.2)


@pytest.mark.parametrize("gain", [0.0, 1.0])
def test_power_into_the_cochlea_is_lost_or_added_along_it(fine, gain):
    frequency = np.array([250.0, 1000.0, 4000.0])
    line, s = fine.line, 2j * np.pi * frequency[:, None]
    wave = solve_tones(line, frequency, gain)
    lost = (
        line.c1 * abs(wave.partition) ** 2 + line.c2 * abs(wave.partition - wave.shear) ** 2
        + line.c3 * abs(wave.shear) ** 2 - (gain * line.k4 / s * wave.shear * np.conj(wave.partition)).real
    )  # fmt: skip
    cochlea = line.cochlea
    along = cochlea.duct_area * np.trapezoid(lost * line.fluid / (2 * cochlea.fluid_density), line.x, axis=1)
    np.testing.assert_allclose(wave.impedance.real, along, rtol=2e-3)


# Worked out before with a separate program, 1 Pa at the eardrum, full amplifier:
# Hz: phase of the stirrup in turns, impedance in 1e10 Pa s/m3 and its angle, largest shear in um, its place in mm
REFERENCE = {
    125: (0.220, 0.623, 66, 2.10, 31.28), 250: (0.183, 1.03, 60, 3.65, 28.60), 500: (0.080, 1.63, 53, 6.54, 25.19),
    1000: (-0.129, 2.43, 44, 6.38, 21.05), 2000: (-0.354, 3.28, 33, 2.21, 16.42),
    4000: (-0.475, 3.90, 23, 0.484, 11.61), 8000: (0.247, 4.13, 17, 0.122, 6.80),
}  # fmt: skip


@pytest.mark.parametrize("frequency", REFERENCE)
def test_steady_tones_agree_with_a_separate_program(fine, frequency):
    turns, size, angle, peak, place = REFERENCE[frequency]
    wave = solve_tones(fine.line, frequency)
    stapes = checks.stapes_velocity(fine, frequency)[0]
    shear = abs(wave.shear[0] * stapes * fine.middle_ear.footplate_area) / (2 * np.pi * frequency) * 1e6
    assert np.angle(stapes) / (2 * np.pi) == pytest.approx(turns, abs=0.002)
    assert abs(wave.impedance[0]) / 1e10 == pytest.approx(size, rel=0.006)
    assert np.degrees(np.angle(wave.impedance[0])) == pytest.approx(angle, abs=1)
    assert shear.max() == pytest.approx(peak, rel=0.006)
    assert fine.line.x[shear.argmax()] * 1e3 == pytest.approx(place, abs=0.02)


# Table II of the paper of the model: share of the length from the base, and sharpness of the shear with the amplifier.
# Four differ by more than 10 %, a known failure. Our own values do not change with the spacing. They hang on the
# amplifier in the extreme: with 2 % less of it, 45 falls to 15 at the first place.
PAPER = [(0.2, 32.3, 46.4), (0.4, 17.1, 26.3), (0.6, 11.0, 10.8), (0.8, 5.9, 5.0), (0.9, 4.0, 3.2)]


@pytest.mark.parametrize("share, paper, ours", PAPER)
def test_sharpness_agrees_with_the_paper_of_the_model(fine, share, paper, ours):
    point = round(share * 3500)
    frequency = 165.4 * (10 ** (2.1 * (1 - share)) - 0.88)
    found = checks.sharpness(fine, point, frequency, "shear")
    assert found == pytest.approx(ours, rel=0.02)
    if share != 0.6:
        pytest.xfail(f"The paper has {paper}, we find {found:.1f}")
    assert found == pytest.approx(paper, rel=0.1)


def test_fluid_pressure_solves_its_equations(ear):
    fluid = Fluid(ear.line, ear.line.m1, ear.middle_ear.footplate_area, 0.9)
    chance = np.random.default_rng(1)
    forces, push = chance.normal(size=(3, 701)), chance.normal(size=3)
    matrix = np.diag(fluid.middle) + np.diag(np.ones(699), 1) + np.diag(np.ones(699), -1)
    right = forces[:, :-1] * fluid.weight
    right[:, 0] += fluid.from_stapes * push
    exact = np.linalg.solve(matrix, right.T).T
    np.testing.assert_allclose(fluid.pressure(forces, push)[:, :-1], exact, rtol=0, atol=1e-9 * np.abs(exact).max())


@pytest.mark.parametrize("gain", [0.0, 1.0])
def test_time_and_frequency_agree(ear, gain):
    """Within 0.3 dB and 0.02 turns, for shear at the matching place and for the stirrup."""
    frequencies = [250, 1000, 4000]
    points = [checks.matching_point(ear, f) for f in frequencies]
    sounds = np.concatenate([tone(f, 1.0, ear.step_s, 0.08, 0.01) for f in frequencies])
    motion = move(ear.middle_ear, ear.line, sounds, ear.step_s, points, gain=gain)
    for number, f in enumerate(frequencies):
        late = round(0.06 / ear.step_s)
        wave = solve_tones(ear.line, f, gain)
        stapes = ear.middle_ear.velocities(f, wave.impedance)["stapes"][0]
        shear = wave.shear[0, points[number]] * stapes * ear.middle_ear.footplate_area / (2j * np.pi * f)
        for signal, exact in (
            (motion.stapes_speed[number, late:], stapes),
            (motion.shear[number, late:, number], shear),
        ):
            # A sine is the imaginary part of the rotating pointer, hence the factor i.
            shift = np.exp(-2j * np.pi * f * late * ear.step_s)
            ratio = 1j * checks.swing(signal, f, ear.step_s) * shift / exact
            assert abs(checks.decibel(ratio)) < 0.3
            assert abs(np.angle(ratio)) / (2 * np.pi) < 0.02


def test_all_energy_that_enters_at_rest_is_lost_in_the_cochlea(ear):
    """Without the amplifier, after a click has died away."""
    click = checks.pip(1000, 0, ear.step_s, 0.03)[None]
    motion = move(ear.middle_ear, ear.line, click, ear.step_s, gain=0.0)
    line, step = ear.line, ear.step_s
    speed1 = np.gradient(motion.partition[0], step, axis=0)
    shear = np.gradient(motion.shear[0], step, axis=0)
    lost = line.c1 * speed1**2 + line.c2 * (speed1 - shear) ** 2 + line.c3 * shear**2
    share = line.fluid / (2 * line.cochlea.fluid_density)
    lost = line.cochlea.duct_area * np.trapezoid((lost * share).sum(axis=0) * step, line.x)
    entered = ear.middle_ear.footplate_area * (motion.base_pressure[0] * motion.stapes_speed[0]).sum() * step
    assert lost == pytest.approx(entered, rel=0.01)


def test_half_the_step_and_half_the_spacing_change_little(ear):
    """At 60 dB, with the amplifier set by the level: at most 0.2 dB for the step and 0.3 dB for the spacing."""
    frequencies = [1000, 4000, 8000]

    def shear(points, step):
        line = Line(ear.line.cochlea, points)
        sounds = np.concatenate([tone(f, amplitude(60), step, 0.03, 0.0025) for f in frequencies])
        motion = move(ear.middle_ear, line, sounds, step, np.arange(0, points, (points - 1) // 350))
        late = round(0.02 / step)
        return np.array([abs(checks.swing(motion.shear[n, late:].T, f, step)).max() for n, f in enumerate(frequencies)])

    usual = shear(701, ear.step_s)
    assert np.abs(checks.decibel(shear(701, ear.step_s / 2) / usual)).max() < 0.2
    assert np.abs(checks.decibel(shear(1401, ear.step_s) / usual)).max() < 0.3


# 4. Hair cell


def test_hair_cell_rests_and_settles_where_no_current_flows(ear):
    cell, step = ear.hair_cell, ear.slow_step_s
    assert cell.steady_voltage() * 1e3 == pytest.approx(-57.66, abs=0.01)
    assert float(cell.channels_open(0.0)) == pytest.approx(0.128, abs=0.001)
    moved = np.array([0.0, -2e-6, 30e-9, 2e-6])
    settled = voltage(cell, np.repeat(moved[:, None], round(0.15 / step), axis=1), step)[:, -1]
    wanted = [cell.steady_voltage(x) for x in moved]
    np.testing.assert_allclose(settled, wanted, atol=1e-6)
    assert settled[1] * 1e3 == pytest.approx(-74.5, abs=0.1)
    assert settled[3] * 1e3 == pytest.approx(-41.8, abs=0.1)


# Worked out before with a separate program: Hz: amplitude and mean shift in mV for a movement of 50 nm
@pytest.mark.parametrize("frequency, swing, shift", [(300, 18.1, -1.8), (1000, 14.4, 1.2), (4000, 2.8, 4.1)])
def test_hair_cell_agrees_with_a_separate_program_and_with_a_finer_step(ear, frequency, swing, shift):
    found = []
    for step in (ear.slow_step_s, ear.slow_step_s / 4):
        times = np.arange(round(0.1 / step)) * step
        volts = voltage(ear.hair_cell, 50e-9 * np.sin(2 * np.pi * frequency * times)[None], step)[0, len(times) // 2 :]
        found.append(
            [abs(checks.swing(volts, frequency, step)) * 1e3, (volts.mean() - ear.hair_cell.steady_voltage()) * 1e3]
        )
    np.testing.assert_allclose(found[0], [swing, shift], atol=0.15)
    np.testing.assert_allclose(found[0], found[1], atol=0.1)


@pytest.mark.parametrize("frequency", [100.0, 1000.0, 5000.0])
def test_hair_cell_with_a_tiny_movement_is_exact(ear, frequency):
    """The equations drawn as straight lines around rest have an exact answer."""
    cell, step, size = ear.hair_cell, 1e-6, 1e-11
    rest, s = cell.steady_voltage(), 2j * np.pi * frequency
    channels, potassium = float(cell.channels_open(0.0)), float(cell.potassium_open(rest))
    opening = float(cell.channels_open(1e-12) - cell.channels_open(-1e-12)) / 2e-12 / (1 + s * cell.channel_time)
    steep = potassium * (1 - potassium) / cell.potassium_slope
    passive = cell.channel_conductance * channels + 2 * cell.potassium_conductance * potassium
    active = cell.potassium_conductance * steep * (
        (rest - cell.fast_voltage) / (1 + s * cell.fast_time) + (rest - cell.slow_voltage) / (1 + s * cell.slow_time)
    )  # fmt: skip
    exact = (
        -cell.channel_conductance * opening * (rest - cell.channel_voltage) / (s * cell.capacitance + passive + active)
    )
    times = np.arange(round(0.08 / step)) * step
    volts = voltage(cell, size * np.sin(2 * np.pi * frequency * times)[None], step)[0, len(times) // 2 :]
    assert abs(checks.swing(volts, frequency, step)) / size == pytest.approx(abs(exact), rel=0.01)


# 5. Synapse and nerve


def test_nerve_settles_at_the_exact_rate_and_loses_no_packet(ear):
    """At a steady voltage: release y = k M / (1 + k M (1 / refill of reserve + 1 / refill of ready))."""
    nerve, step, rest = ear.nerve, ear.slow_step_s, ear.hair_cell.steady_voltage()
    volts = np.full((1, round(1.5 / step)), rest + 0.015)
    for kind, wanted in enumerate((164, 150, 145)):
        packets, left = release(nerve, kind, volts, rest, step)
        most, at_rest = nerve.release_most[kind], nerve.release_at_rest[kind]
        opened = 1 / (1 + (most - at_rest) / at_rest * np.exp(-0.015 / nerve.voltage_slope))
        ready_at_rest = nerve.ready_size * (1 - at_rest / nerve.refill_reserve - at_rest / nerve.refill_ready)
        k = most * opened / ready_at_rest * nerve.ready_size
        exact = k / (1 + k * (1 / nerve.refill_reserve + 1 / nerve.refill_ready))
        assert packets[0, -1] == pytest.approx(exact, rel=1e-4)
        rate = pulse_rate(nerve, packets, step)[0]
        assert rate[-1] == pytest.approx(exact / (1 + 2 * exact * nerve.refractory_time), rel=2e-3)
        assert rate[round(0.3 / step)] == pytest.approx(wanted, abs=1)  # a separate program, which was not yet steady
        # Slowly refilled and released packets explain what is left in the stores.
        reserve = nerve.reserve_size * (1 - packets[0, -1] / nerve.refill_reserve)
        assert left.reserve[0] == pytest.approx(reserve, rel=1e-4)


def test_nerve_without_sound_stays_at_its_rate(ear):
    rates = hair_cells_and_nerve(ear, np.zeros((1, 5000, 1)))[2][:, 0, :, 0]
    np.testing.assert_allclose(rates[:, -1], [64.6, 9.9, 1.0], atol=0.05)
    np.testing.assert_allclose(rates, np.repeat(rates[:, :1], 5000, axis=1), rtol=1e-6)


def test_random_pulses_have_the_same_rate(ear):
    """20,000 fibres, a 1 kHz tone at 40 dB. In windows of 5 ms, within four standard errors and 2 %."""
    fibres, step = 20000, ear.slow_step_s
    point = checks.matching_point(ear, 1000)
    motion = move(
        ear.middle_ear,
        ear.line,
        tone(1000, amplitude(40), ear.step_s, 0.05, 0.0025),
        ear.step_s,
        [point],
        ear.keep_every,
    )
    _, packets, rates = hair_cells_and_nerve(ear, motion.shear_speed)
    chance = np.random.default_rng(1)
    count = np.zeros(packets.shape[2])
    fires = pulses(ear.nerve, np.broadcast_to(packets[0, 0, :, 0], (fibres, len(count))), step, chance)
    drawn = fires.reshape(fibres, 10, -1).sum(axis=2) / 0.005
    means, errors = drawn.mean(axis=0), drawn.std(axis=0) / np.sqrt(fibres)
    wanted = rates[0, 0, :, 0].reshape(10, -1).mean(axis=1)
    late = slice(1, None)  # at the start all drawn fibres are ready, unlike in the mean
    assert (np.abs(means - wanted)[late] < 4 * errors[late] + 0.02 * wanted[late]).all()
    assert means[2:].mean() == pytest.approx(wanted[2:].mean(), rel=0.01)


def test_steady_release_gives_the_rate_of_a_dead_time_and_a_wait(ear):
    packets = np.full((2, 10000), [[100.0], [2000.0]])
    fires = pulses(ear.nerve, np.repeat(packets, 8000, axis=0), ear.slow_step_s, np.random.default_rng(2))
    drawn = fires[:, 1000:].reshape(2, -1).mean(axis=1) / ear.slow_step_s
    np.testing.assert_allclose(drawn, steady_rate(ear.nerve, packets[:, 0]), rtol=0.015)


# Worked out before with a separate program: mean rate from 10 to 50 ms, 1 kHz, levels at the eardrum
LEVELS = [0, 6, 10, 20, 30, 40, 60]
RATES = [[74, 85, 100, 184, 236, 242, 249], [12, 14, 18, 54, 131, 153, 175], [1, 1, 2, 8, 71, 112, 141]]


def test_whole_chain_agrees_with_a_separate_program(ear):
    """Within 5 %, or 1.5 pulses each second."""
    point = checks.matching_point(ear, 1000)
    sounds = tone(1000, amplitude(LEVELS), ear.step_s, 0.05, 0.0025)
    motion = move(ear.middle_ear, ear.line, sounds, ear.step_s, [point], ear.keep_every)
    found = hair_cells_and_nerve(ear, motion.shear_speed)[2][:, :, round(0.01 / ear.slow_step_s) :, 0].mean(axis=2)
    np.testing.assert_allclose(found, RATES, rtol=0.05, atol=1.5)


def test_ear_signal_is_the_chain_of_its_links(ear):
    sound = tone(1000, amplitude([30, 60]), ear.step_s, 0.01, 0.0025)
    signal = ear_signal(sound, ear, [100, 421])
    at_eardrum = ear.outer_ear.to_eardrum(sound, ear.step_s)
    motion = move(ear.middle_ear, ear.line, at_eardrum, ear.step_s, [100, 421], ear.keep_every)
    np.testing.assert_array_equal(signal.motion.shear_speed, motion.shear_speed)
    assert signal.voltage.shape == (2, 1250, 2)
    assert signal.rate.shape == signal.release.shape == (3, 2, 1250, 2)
