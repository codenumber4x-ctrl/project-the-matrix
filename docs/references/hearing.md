# Hearing test case

One human ear, from sound in the open to pulses in the hearing nerve. Every link is a published model, and the
whole is compared with measurements in people. First run on 28 December 2026.
[Decision 0026](../decisions/0026-inner-ear-as-a-test-case.md) allows it.

```bash
pixi run matrix-python examples/hearing.py runs/hearing    # under a minute on two cores
```

`examples/hearing.yaml` describes the chain: shapes, models, every value with unit and source, sound, and outputs.
`examples/hearing-measured.yaml` holds the measurements, their sources, and the limits.

## The links

```mermaid
flowchart LR
  A["Sound in the open"] --> B["Outer ear<br/>table"] --> C["Middle ear<br/>circuit"]
  C <--> D["Cochlea<br/>line with amplifier"] --> E["Hair cell<br/>circuit"] --> F["Nerve<br/>three stores"]
```

| Link | File | Model | Stands on |
|---|---|---|---|
| Outer ear | `devices/sensors/outer_ear.py` | Table of a head for tests, ITU-T P.58 | People |
| Middle ear | `devices/sensors/middle_ear.py` | O'Connor and Puria 2008, through two later works | People |
| Cochlea | `devices/sensors/cochlea.py` | Neely and Rasetshwane 2017 | Fitted to people |
| Hair cell | `devices/sensors/hair_cell.py` | Verhulst, Altoe, Vasilkov 2018 | Gerbil, guinea pig, fits |
| Nerve | `devices/nerves/hearing.py` | The same | Gerbil, fits |
| All together | `devices/sensors/ear.py` | | |

Middle ear and cochlea are solved together at each step, because the cochlea pushes back. The others follow one
after the other. A new model of a link gets a name in `MODELS` in `ear.py`, and that name in the settings file.
No link uses a shape yet.

**Fitted by us, not published:** the delay of the eardrum, 40 µs, and the gain of the hair bundle, 4.94 ms.

## Each link alone

| Check | Result | Limit |
|---|---|---|
| Outer ear: steady tone against the table | At most 0.05 dB | 0.05 dB |
| Middle ear against its equations, and balance of power | 1 part in 10⁹ | The same |
| Cochlea with even values against the exact wave | Below 0.1 %, falls four times with half the spacing | 0.1 % |
| Power into the cochlea against power lost along it | At most 0.2 % | 0.2 % |
| Energy of a click, over time | At most 1 % | 1 % |
| Time against frequency, amplifier off and full | At most 0.3 dB | 0.3 dB |
| Half the time step, at 60 dB | At most 0.2 dB | 0.2 dB |
| Hair cell against the exact answer for a tiny movement | At most 1 % | 1 % |
| Nerve at a steady voltage against the exact rate | At most 0.2 % | 0.2 % |
| 20,000 random fibres against the mean rate | At most 1 % | 1 % |
| **Sharpness against the paper of the cochlea model** | **Four of five differ by 15 to 54 %** | 10 % |

**The last row is open.** At the five places of the paper we find 46.4, 26.3, 10.8, 5.0, and 3.2. The paper prints 32.3,
17.1, 11.0, 5.9, and 4.0. Our values do not change with the spacing. They hang on the amplifier in the extreme:
2 % less of it turns 46 into 15. So a small difference in the method of the authors may explain it, but we do not know.

## Compared with people

33 of 53 comparisons pass. The nine places are no real test, because the model was built to follow that map.

| Compared | Result |
|---|---|
| Speed of the stirrup, 366 ears | All 8 frequencies inside |
| Pressure across the partition | 20.4 dB, inside 10 to 28 dB |
| Impedance of the cochlea | Inside from 250 to 2000 Hz. **125 Hz: 12.4 dB too low**, 9.8 allowed |
| Sharpness | **All 4 fail.** 10.6 at 1 kHz is too low. 18.7, 36.3, and 45.3 at 2, 4, and 8 kHz are too high |
| Delay of a quiet tone | **All 4 fail**, 2.3 ms instead of 4.9 to 6.1 ms at 1 kHz |
| Onset of a loud tone pip | Inside from 250 to 1000 Hz. **Too early at 2 and 4 kHz**, with and without amplifier |
| Rate of the nerve without sound | **45.9 pulses each second**, limit 39 |
| Fast adaptation | **3.6 to 4.8 ms**, limit 3.1 ms |
| Hearing threshold | Inside at 5 of 8 frequencies. **Too high at 125, 3150, and 4000 Hz**, by 10, 11, and 14 dB |

**250 Hz stands on the edge twice.** Its threshold of 18.4 dB has a limit of 18.9 dB. Its onset at a loud level is
5.79 ms, limit 5.91 ms, for the movement of the partition. The shear gives 5.93 ms, which would fail.

The tests expect these failures with their values, so a change is noticed. No limit was widened, and no value was
set, to make one pass.

## What it is not

- Above about 45 dB at the eardrum, the hair bundle moves further than a real one can. Only the voltage counts there.
- Nobody has measured the voltage of this cell in people.
- One ear, and sound from the front only. The canal is part of the table.
- The filter of the outer ear has no measured phase. It takes the shortest delay that fits.
- Without its amplifier, the cochlea is not the ear of a dead person. Its largest movement is only 12.9 dB above that of the
  stirrup at 11 kHz. Ears of the dead are said to reach more than 30 dB. We have not opened that source, so it is not compared.
- The atlas has no usable ear canal or duct of the cochlea, see [ear shapes](ear-shapes.md). Its sizes are shown beside
  those of the circuit, and not used: eardrum 83.7 against 60 mm², footplate 3.73 against 3.14 mm².

## Next

Replace one link at a time by a 3D calculation: first the middle ear, then the cochlea without amplifier. Three
things would help: the paper of O'Connor and Puria 2008, the reason for the open row above, and a delay along the
nerve from its path in the atlas, with a published speed.
