# Muscle data for the gracilis

Published human data that could judge the muscle model, what it says, and where it is weak. Checked
on 27 December 2026.

This page is a reference. The owner did not take the gracilis as the [first
muscle](../decisions/0019-gracilis-first.md) and starts with the [whole
body](../decisions/0020-whole-body-first.md). The owner
allows its measurements as test data only, to judge the model.

## The muscle: gracilis

The gracilis is a long, thin muscle on the inner thigh. Surgeons sometimes move it to the arm to
bend the elbow after a nerve injury. During that operation, one research group measured its
force directly in living people. We found no other human muscle with resting force, active
force, length, and twitch measured on the whole muscle.

The mockup shows a biceps as a sample.

## Source for each test

| Test | Source | People | Licence |
|---|---|---|---|
| TST-MUS-103 Passive stretch | [Persad 2021](https://doi.org/10.1242/jeb.242722) | 11 | Publisher's own. Cite the numbers, do not copy figures |
| TST-MUS-104 Fixed lengths | [Binder-Markey 2023](https://doi.org/10.1113/JP284092), [Wang 2025](https://doi.org/10.1113/JP288322) | 19 | CC BY listed for the first, to confirm on the paper. None found for the second |
| TST-MUS-105 Fixed loads | [Degens 2025](https://doi.org/10.1002/jez.70015), with [open data](https://doi.org/10.23634/MMU.00640738) | 85 single fibres | CC BY 4.0 |
| TST-MUS-106 Twitch | [Persad 2022](https://doi.org/10.1038/s41598-022-09861-y) | 17 | CC BY 4.0 |
| TST-MUS-107 Fatigue | [Frey Law and Avin 2010](https://doi.org/10.1080/00140130903389068) | 194 studies | Publisher's own. Cite the numbers |

Only numbers and their sources are stored here. Figures and papers are not.

## Values

JC1 to JC4 are the four leg positions used in the operation, from short to long muscle.

**Resting muscle** (Persad 2021, abstract)

| | JC1 | JC4 |
|---|---|---|
| Force | 0.90 ± 0.21 N | 16.50 ± 2.64 N |
| Sarcomere length | 3.24 ± 0.08 µm | 3.63 ± 0.07 µm |
| Stress | Not in the abstract | 27.8 ± 5.5 kPa |

Muscle length grew by 3.3, 7.7, 10.5, and 13.4 cm at JC1 to JC4.

**Active muscle** (Binder-Markey 2023, abstract and search summary)

| Value | Result |
|---|---|
| Peak stress | 171 ± 84 kPa |
| Best fibre length | 12.9 ± 3.3 cm, from 12 people |
| Cross-section | 13.1 ± 7.1 cm² |

Wang 2025 reports that the sliding filament curve explains 79.7 % of the variation in force.

**Speed** (Degens 2025, human thigh fibres at 15 °C, mean ± standard deviation, calculated from
the open data)

| Fibre | Number | Top speed, lengths per second | Curve shape, a/P0 |
|---|---|---|---|
| Slow, type I | 39 | 0.373 ± 0.065 | 0.066 ± 0.016 |
| Fast, type II | 46 | 0.939 ± 0.178 | 0.099 ± 0.020 |

The means match the paper's own table.

**Twitch** (Persad 2022, medians read by eye from figure 16, 0.5 Hz, about ± 2 ms for the peak
and ± 5 ms for the fall)

| | JC1 | JC2 | JC3 | JC4 |
|---|---|---|---|---|
| Time to peak | 65 ms | 70 ms | 82 ms | 94 ms |
| Start to half fall | 136 ms | 127 ms | 174 ms | 204 ms |

**Holding time** (Frey Law and Avin 2010, `time = b0 x level^b1`, calculated)

| Joint | 20 % | 50 % | 80 % |
|---|---|---|---|
| All joints | 531 s | 86 s | 34 s |
| Elbow | 630 s | 83 s | 29 s |
| Knee | 399 s | 71 s | 29 s |

## Setting and judging

The same number never does both jobs.

| Test | Sets the model | Judges it |
|---|---|---|
| Passive stretch | JC1 and JC4 | JC2 and JC3 |
| Fixed lengths | Peak stress and best length | Force at the other positions |
| Fixed loads | Half of the fibres, chosen at random once | The other half |
| Twitch | JC1 and JC3 | JC2 and JC4 |
| Fatigue | Holding times at 30, 40, 60, and 70 % | Holding times at 20, 50, and 80 % |

For fixed loads, "within 10 %" is read as the speed at each load, compared with the published
speed at that load.

## Weak spots

| Problem | Why it matters | What we do |
|---|---|---|
| The two studies disagree on fibre length: 23.1 cm and 12.9 cm | Stretch and stress depend on it. Cross-sections differ too, 6.8 and 13.1 cm² | Compare measured force and muscle length first. Report stress for both |
| People differ far more than our limit: 171 ± 84 kPa | Passing within 10 % means a match to the average, not to every person | State this in the report |
| Speed was measured on single fibres at 15 °C | It does not prove the speed of a whole warm muscle | Run this test as a fibre at 15 °C. Whole-muscle speed stays **not validated** |
| Fatigue levels come from one fitted curve | It checks the shape of the model, not an independent group | Look for a newer, separate study |
| Endurance was measured on whole joints, not on the gracilis | Several muscles share the work | Compare with the range between joints |
| Twitch values were read from a small figure | Reading error of a few percent | Replace with the authors' numbers |
| Passive values at JC2 and JC3 are not in the abstract | The test cannot run without them | Read the full paper |

## Still needed

1. Full text of Persad 2021, Binder-Markey 2023, and Wang 2025. The publishers' sites block
   automatic reading, so a person must download them.
2. The raw measurements. Persad 2022 says that the authors give them on request. They would
   allow a split by person, which is stronger than a split by position.
3. Whole-muscle speed in living people, and an independent fatigue study.
4. Proof that Z-Anatomy's gracilis can be meshed, with its tendons.

## Looked at and not used

| Source | Reason |
|---|---|
| [Bohm 2019, soleus](https://doi.org/10.1098/rspb.2019.2560) | Its speed curve is calculated, not measured |
| [Nikolaidou 2017, thigh, open data](https://zenodo.org/records/4966499) | Same reason for speed. Possible second check of length |
| [Zoughaib 2025, twitch preprint](https://doi.org/10.1101/2025.04.23.650262) | Not reviewed yet. No open licence found |
| Guinea fowl, mouse, and rabbit data | Not human |
