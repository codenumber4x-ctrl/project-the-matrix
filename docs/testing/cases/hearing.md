# Hearing tests

From sound to nerve signals, link by link, then as a whole. See [Hearing](../../components/hearing.md).

All 32 are proposals. Only the owner approves tests. A **known failure** means that our trial program of 28 December 2026 did not reach
the limit. The limit stays, and the failure is stored with its value.

| Tag | Covers |
|---|---|
| `first` | The first chain, steps H1 to H5 |
| `3D` | Links solved on true shapes, steps H6 to H11 |
| `later` | Path to the brain, and balance |

```{needtable}
:filter: docname == "testing/cases/hearing"
:columns: id as "Test";title as "Name";tags as "Kind"
:style: table
:sort: id
```

```{test} Gain of the outer ear
:id: TST-HEAR-101
:status: planned
:tags: unit, first, hearing
:links: TST-HEAR-001, REQ-HEAR-001

**Do:** Read the gain at every frequency of the table, and halfway between two of them.

**Compare with:** [ITU-T P.58](https://www.itu.int/rec/T-REC-P.58-202303-I), table 2.

**Pass:** Within 0.01 dB. A frequency outside 100 Hz to 16 kHz gives a warning.
```

```{test} Middle ear against its reference
:id: TST-HEAR-102
:status: planned
:tags: verification, first, hearing
:links: TST-HEAR-001, REQ-HEAR-001

**Do:** Run the circuit with 1 Pa at the eardrum, the resistor as load, and a delay of 40 µs.

**Compare with:** Speed of the stirrup from two separate programs of ours, in dB for 1 µm/s/Pa.

**Pass:** Within 0.1 dB.

| Hz | 125 | 250 | 500 | 1000 | 2000 | 3000 | 4000 | 6000 | 8000 |
|---|---|---|---|---|---|---|---|---|---|
| dB | 27.1 | 33.0 | 38.2 | 41.3 | 37.6 | 32.9 | 29.8 | 26.6 | 25.9 |
```

```{test} Stirrup against 366 human ears
:id: TST-HEAR-103
:status: planned
:tags: validation, first, hearing
:links: TST-HEAR-001, REQ-HEAR-001

**Do:** Run links 2 and 3 together with 1 Pa at the eardrum.

**Compare with:** [Koch 2022](https://pmc.ncbi.nlm.nih.gov/articles/PMC9568555/), table 2: the range that holds 95 % of ears.

**Pass:** Inside the range at all 8 frequencies. Not fully independent: the delay was fitted to the means of the same table.

| Hz | 125 | 250 | 500 | 1000 | 2000 | 3000 | 4000 | 6000 |
|---|---|---|---|---|---|---|---|---|
| Lowest, dB for 1 µm/s/Pa | 14.7 | 17.8 | 24.1 | 31.3 | 24.0 | 17.4 | 12.0 | 6.0 |
| Highest | 38.0 | 41.6 | 49.4 | 52.0 | 48.7 | 47.1 | 48.4 | 42.9 |
```

```{test} Pressure across the membrane
:id: TST-HEAR-104
:status: planned
:tags: validation, first, hearing
:links: TST-HEAR-001, REQ-HEAR-001

**Do:** Find the largest pressure between the two ducts for each pascal at the eardrum, near 1 kHz.

**Compare with:** [Nakajima 2009](https://pmc.ncbi.nlm.nih.gov/articles/PMC2644388/): 10 to 28 dB between ears.

**Pass:** 10 to 28 dB.
```

```{test} Cochlea against its reference
:id: TST-HEAR-105
:status: planned
:tags: verification, first, hearing
:links: TST-HEAR-001, REQ-HEAR-001

**Do:** Run links 2 and 3 with 3,501 slices, full gain, and 1 Pa at the eardrum.

**Compare with:** Two separate programs of ours.

**Pass:** Size within 1 %, place within 0.02 mm, angle within 1 degree. With 701 slices, the shear changes by less than 0.1 dB.

| Hz | Resistance Zc, 1e10 Pa s/m³ | Angle, degrees | Largest shear, µm | At, mm |
|---|---|---|---|---|
| 125 | 0.623 | 66 | 2.10 | 31.28 |
| 250 | 1.03 | 60 | 3.65 | 28.60 |
| 500 | 1.63 | 53 | 6.54 | 25.19 |
| 1000 | 2.43 | 44 | 6.38 | 21.05 |
| 2000 | 3.28 | 33 | 2.21 | 16.42 |
| 4000 | 3.90 | 23 | 0.484 | 11.61 |
| 8000 | 4.13 | 17 | 0.122 | 6.80 |
```

```{test} Place of each tone
:id: TST-HEAR-106
:status: planned
:tags: verification, first, hearing
:links: TST-HEAR-001, REQ-HEAR-001

**Do:** Find the place of the largest shear from 125 Hz to 8 kHz.

**Compare with:** The human map `f = 165.4 (10^(2.1 (1 - x/L)) - 0.88)` Hz, of [Greenwood](https://doi.org/10.1121/1.399052).

**Pass:** Within 0.35 mm, 1 % of the length. This checks the program, not the model, which was built to follow a human map.
```

```{test} Resistance of the cochlea
:id: TST-HEAR-107
:status: planned
:tags: validation, first, hearing
:links: TST-HEAR-001, REQ-HEAR-001

**Do:** Calculate pressure divided by flow at the stirrup, from 125 to 2000 Hz.

**Compare with:** [Frear 2018](https://pmc.ncbi.nlm.nih.gov/articles/PMC6923800/), table 2: 3.04e10 Pa s/m³ beside a mass of 6.46e7 N s²/m⁵.

**Pass:** Within 9.8 dB, 1.96 times the spread of 5 dB. **Known failure** at 125 Hz: 12.4 dB too low.
```

```{test} Sharpness of tuning
:id: TST-HEAR-108
:status: planned
:tags: validation, first, hearing
:links: TST-HEAR-001, REQ-HEAR-001

**Do:** Calculate the equivalent width of tuning of the membrane's speed, at full gain.

**Compare with:** [Shera 2002](https://pmc.ncbi.nlm.nih.gov/articles/PMC122516/), table 1. The limits are the 95 % range of the mean line, not of people.

**Pass:** 1 kHz: 11.7 to 13.7. 2 kHz: 13.8 to 17.6. 4 kHz: 16.3 to 22.6. 8 kHz: 19.3 to 29.0. **Known failures:** 10.7, 18.6, 35.7, 44.7.
```

```{test} Delay of quiet tones
:id: TST-HEAR-109
:status: planned
:tags: validation, first, hearing
:links: TST-HEAR-001, REQ-HEAR-001

**Do:** Calculate the delay of the membrane at 40 dB.

**Compare with:** The same table. Its method is disputed, so this is one end of the range.

**Pass:** 1 kHz: 4.9 to 6.1 ms. 2 kHz: 3.0 to 4.1. 4 kHz: 1.9 to 2.8. 8 kHz: 1.1 to 1.9. **Known failures:** 2.55, 1.55, 1.15, 0.95 ms.
```

```{test} Delay inside human ears
:id: TST-HEAR-110
:status: planned
:tags: validation, first, hearing
:links: TST-HEAR-001, REQ-HEAR-001

**Do:** Play the tone pips of the paper at 110 dB, without gain. The start is where 10 % of the largest value is reached.

**Compare with:** [Polak 2022](https://pmc.ncbi.nlm.nih.gov/articles/PMC8946056/), table 1: 16 people with implants. Mean and 1.96 SD.

**Pass:** 250 Hz: 3.79 to 5.91 ms. 500 Hz: 2.32 to 4.00. 1 kHz: 1.37 to 3.01. 2 kHz: 0.89 to 1.75. 4 kHz: 0.84 to 1.34. **Known failures** at 2 and 4 kHz: 0.72 and 0.36 ms.
```

```{test} Time and frequency agree
:id: TST-HEAR-111
:status: planned
:tags: verification, first, hearing
:links: TST-HEAR-001, REQ-HEAR-001

**Do:** Run tones of 125 Hz to 8 kHz in time at a fixed gain, until they are steady.

**Compare with:** The same case solved one frequency at a time.

**Pass:** Within 0.3 dB. Half the time step changes the shear by at most 0.2 dB.
```

```{test} Hair cell against its reference
:id: TST-HEAR-112
:status: planned
:tags: verification, first, hearing
:links: TST-HEAR-001, REQ-HEAR-001

**Do:** Let the cell rest, close and open all channels, then move the bundle by 50 nm at 300, 1000, and 4000 Hz.

**Compare with:** Our trial program, with a step four times smaller.

**Pass:** Rest -57.66 mV, limits -74.5 and -41.8 mV, all within 0.05 mV. Swing 18.1, 14.4, and 2.8 mV, and shift -1.8, 1.2, and 4.1 mV, within 0.1 mV.
```

```{test} Nerve rate against random fibres
:id: TST-HEAR-113
:status: planned
:tags: verification, first, hearing
:links: TST-HEAR-001, REQ-HEAR-001

**Do:** Play 1 kHz at 40 dB. Calculate the rate from 10 to 50 ms, and count spikes of 20,000 random fibres.

**Compare with:** Each other.

**Pass:** Within 1 %. Two runs with the same seed give the same spikes.
```

```{test} Resting rate and fast tiring of the nerve
:id: TST-HEAR-114
:status: planned
:tags: validation, first, hearing
:links: TST-HEAR-001, REQ-HEAR-001

**Do:** Average the 19 fibres of one place without sound, and fit the fast fall after a tone near 4 kHz begins.

**Compare with:** [Huet 2022](https://pmc.ncbi.nlm.nih.gov/articles/PMC8936603/), 8 people. Mean and 1.96 SD, taking the printed errors as standard errors.

**Pass:** 5 to 39 for each second, and 2.3 to 3.1 ms. **Known failures:** 46 for each second, and 4.2 ms at 40 dB.
```

```{test} Hearing threshold of the whole chain
:id: TST-HEAR-115
:status: planned
:tags: validation, first, hearing
:links: TST-HEAR-001, REQ-HEAR-001

**Do:** Fit the bundle gain once at 1 kHz, then find the level at which a fibre with high resting rate gains 20 spikes for each second.

**Compare with:** ISO 389-7:2005, with the spread in ISO 28961:2012.

**Pass:** Distance from the middle value at most 1.96 SD. **Known failures** at 125, 3150, and 4000 Hz: 9.3, 11.8, and 15.5 dB.

| Hz | 125 | 250 | 500 | 2000 | 3150 | 4000 | 6300 | 8000 |
|---|---|---|---|---|---|---|---|---|
| Limit, dB | 7.4 | 7.5 | 6.9 | 10.0 | 9.6 | 9.5 | 10.5 | 11.3 |
```

```{test} Known failures stay visible
:id: TST-HEAR-116
:status: planned
:tags: unit, first, hearing
:links: TST-HEAR-001, REQ-HEAR-003

**Do:** Run all comparisons with people. Then change one value of link 3 by 10 %.

**Compare with:** The stored list of known failures with their sizes.

**Pass:** Each one is still there within 0.5 dB or 5 %. A failure that changes or disappears stops the test, and a new one does too.
```

```{test} Every result says what it rests on
:id: TST-HEAR-117
:status: planned
:tags: contract, first, hearing
:links: TST-HEAR-001, REQ-HEAR-003

**Do:** Ask for the origin of each result. Then play 80 dB.

**Compare with:** The list of values with source and species.

**Pass:** Each value is marked human, animal, or fitted. Above 45 dB at the eardrum, the bundle's movement carries the warning.
```

```{test} Nothing is counted twice
:id: TST-HEAR-118
:status: planned
:tags: contract, first, hearing
:links: TST-HEAR-001, REQ-HEAR-002

**Do:** Give link 2 both the resistor and the cochlea. Then join them correctly and follow flow and energy without gain.

**Compare with:** The flow of the stirrup, and the energy taken by all dampers.

**Pass:** The first is refused. Flow agrees within 1e-9. Energy in and out agree within 1 %.
```

```{test} One link is exchanged
:id: TST-HEAR-119
:status: planned
:tags: integration, first, hearing
:links: TST-HEAR-001, REQ-HEAR-002

**Do:** Replace link 2 by a table of its own answers.

**Compare with:** The chain before the exchange.

**Pass:** Rates differ by less than 0.5 %. No other link's settings change.
```

```{test} Same ear from three interfaces
:id: TST-HEAR-120
:status: planned
:tags: end to end, first, hearing
:links: TST-HEAR-001, REQ-HEAR-001, REQ-START-001

**Do:** Run 1 kHz at 40 dB from the window, command line, and Python.

**Compare with:** Each other.

**Pass:** The same numbers and the same study file.
```

```{test} Eardrum at rest with fine elements
:id: TST-HEAR-121
:status: planned
:tags: verification, 3D, hearing
:links: TST-HEAR-001, REQ-HEAR-002, REQ-MESH-003

**Do:** Press on the true eardrum with ten-point elements or shells, with and without a fixed hammer. Halve the size once.

**Compare with:** The finest mesh.

**Pass:** Movement changes by less than 2 %. A shell and a solid agree within 5 %.
```

```{test} Middle ear in 3D
:id: TST-HEAR-122
:status: planned
:tags: validation, 3D, hearing
:links: TST-HEAR-001, REQ-HEAR-002

**Do:** Vibrate the 3D eardrum, bones, and ligaments, with link 3 as load. All material values come from one paper.

**Compare with:** The table of 366 ears in {need}`TST-HEAR-103`.

**Pass:** Inside the range at all 8 frequencies. Half the element size changes it by less than 2 dB.
```

```{test} Fluid on both sides of a membrane
:id: TST-HEAR-123
:status: planned
:tags: cross-check, 3D, hearing
:links: TST-HEAR-001, REQ-HEAR-002, REQ-PHY-004

**Do:** Solve one slice of a real cochlea at 1 kHz with one frequency at a time, and with a second tool.

**Compare with:** Each other. If FEBio is the second tool, it runs in time.

**Pass:** Movement within 1 dB and 10 degrees. Time and memory are recorded.
```

```{test} Cochlea of a published model
:id: TST-HEAR-124
:status: planned
:tags: cross-check, 3D, hearing
:links: TST-HEAR-001, REQ-HEAR-002

**Do:** Solve the open mesh and values of Kersten 2024 at 100 Hz.

**Compare with:** Its own result: 1.79e10 Pa s/m³ between the ducts.

**Pass:** Within 5 %.
```

```{test} Passive cochlea against dead human ears
:id: TST-HEAR-125
:status: planned
:tags: validation, 3D, hearing
:links: TST-HEAR-001, REQ-HEAR-002

**Do:** Solve the passive 3D cochlea from 0.2 to 14 kHz. Find the place of the peak, the size at the peak, and the share of the area that the membrane moves.

**Compare with:** [Raufer 2019](https://pmc.ncbi.nlm.nih.gov/articles/PMC6628837/), 6 ears, and [Tubelli 2025](https://pmc.ncbi.nlm.nih.gov/articles/PMC12411332/).

**Pass:** Peak within 1 mm of the map moved half an octave toward the base. Membrane 12 to 42 % of the moved area below its best frequency. Peak 32 to 33 dB above the stirrup is reported only, because it comes without a spread.
```

```{test} Smaller elements, same wave
:id: TST-HEAR-126
:status: planned
:tags: verification, 3D, hearing
:links: TST-HEAR-001, REQ-HEAR-002, REQ-MESH-003

**Do:** Halve the elements of the 3D cochlea at three frequencies.

**Compare with:** The coarser answer.

**Pass:** Peak moves less than 0.2 mm and 1 dB.
```

```{test} Cost of a 3D ear
:id: TST-HEAR-127
:status: planned
:tags: performance, 3D, hearing
:links: TST-HEAR-001, REQ-HEAR-002, REQ-RUN-002

**Do:** Estimate a study of 18 frequencies from one, then run it.

**Compare with:** Time and memory measured.

**Pass:** Memory within 20 % of the estimate, time within a factor of 2.
```

```{test} Outer ear in 3D
:id: TST-HEAR-128
:status: planned
:tags: validation, 3D, hearing
:links: TST-HEAR-001, REQ-HEAR-002

**Do:** Solve the air round a real head with its canal, for sound from the front.

**Compare with:** ITU-T P.58, table 2, with its tolerances.

**Pass:** Inside the tolerance from 100 Hz to 10 kHz.
```

```{test} Ear shapes stay private
:id: TST-HEAR-129
:status: planned
:tags: security, 3D, hearing
:links: TST-HEAR-001, REQ-HEAR-004, REQ-OUT-002

**Do:** Export a project with ear shapes, meshes, and pictures.

**Compare with:** The list of private items.

**Pass:** None is in the export, and each is named. A user must choose each one to include it, and sees its licence.
```

```{test} A missing part is named, not drawn
:id: TST-HEAR-130
:status: planned
:tags: contract, 3D, hearing
:links: TST-HEAR-001, REQ-HEAR-004

**Do:** Ask for the ear canal and a usable duct of the Z-Anatomy ear. Then fit a stirrup to the window of another person.

**Compare with:** The list of missing parts in [ear shapes](../../references/ear-shapes.md).

**Pass:** The first two stop with the part's name. The fit reports move, scale, largest gap, and overlap.
```

```{test} Times between brain waves
:id: TST-HEAR-131
:status: planned
:tags: validation, later, hearing
:links: TST-HEAR-001, REQ-HEAR-001

**Do:** Play a loud click and take the largest value of nerve, cochlear nucleus, and inferior colliculus.

**Compare with:** [Cargnelutti 2017](https://pmc.ncbi.nlm.nih.gov/articles/PMC9444743/), table 2, 60 adults. Mean and 1.96 SD.

**Pass:** I to III: 1.86 to 2.40 ms. III to V: 1.50 to 2.20 ms. I to V: 3.57 to 4.39 ms.
```

```{test} A canal feels a turn
:id: TST-HEAR-132
:status: planned
:tags: verification, later, hearing
:links: TST-HEAR-001, REQ-HEAR-001

**Do:** Turn the head at 2 degrees for each second, at once.

**Compare with:** [Squires 2004](https://arxiv.org/abs/physics/0305100): 35 pL at the cupula, falling with 4.2 s.

**Pass:** Volume within 3 %. Time within 1 %.
```
