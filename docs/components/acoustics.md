# Sound and room acoustics

**Goal:** given a sound in a place, compute what reaches each of the robot's ears, and what
its microphones send to the controller.

```mermaid
flowchart LR
  A[Source: recording or vibrating part] --> B[Room, objects, robot body]
  B --> C[Low frequencies: waves]
  B --> D[High frequencies: rays]
  C --> E[Join]
  D --> E
  E --> F[Response at each ear]
  F --> G[Apply to the recording]
  G --> H[Microphone, circuit, digitiser]
  H --> I[WAV, plots, controller]
```

![Sound window of the mockup](../../design/gui/screens/window-sound-dark.webp)

*Sound window in the mockup, with sample data.*

## The equations

Sound in still air is a small pressure change `p`:

```text
d2p/dt2 = c^2 div(grad p) + source
c = 331.3 sqrt(1 + T/273.15)  m/s, with T in Celsius
```

At a surface, impedance `Z` states how much is reflected. For sound arriving straight on:

```text
reflection R = (Z - rho c) / (Z + rho c)        absorbed part = 1 - |R|^2
```

What an ear hears is the source recording combined with the room's response `h`:

```text
p_ear(t) = sum over sources of  h(t) * s(t)      (* is convolution)
```

The slow part is computing `h`. After that, any new recording from the same place is quick.

## Simple to advanced

| Level | Method | Gives | Use |
|---|---|---|---|
| 1 | Direct path and distance | Level and delay | Quick checks |
| 2 | Mirror-image sources and rays | Echoes and reverberation | High frequencies, large rooms |
| 3 | Waves on a grid | Everything, including bending round objects | Low frequencies, the robot's head |
| 4 | Waves and rays joined | Full range | Normal final result |
| 5 | Waves with moving air or vibrating solids | Wind, structure-borne sound | Later research |

## Cost of the wave method

For a 60 cubic metre room, with ten grid cells per wavelength:

| Highest frequency | Cell size | Cells |
|---|---|---|
| 1 kHz | 34 mm | About 1.5 million |
| 2 kHz | 17 mm | About 12 million |
| 4 kHz | 8.6 mm | About 95 million |
| 8 kHz | 4.3 mm | About 760 million |
| 20 kHz | 1.7 mm | About 12 billion |

Work grows with the fourth power of frequency, because time steps shrink too. PFFDTD offers
a more efficient grid that needs fewer cells.

## Joining waves and rays

1. Choose a joining frequency from the memory available, and no lower than about four times
   the room's Schroeder frequency, `2000 sqrt(T60 / V)`, where possible.
2. Compute both methods over an overlapping band.
3. Match their level using the direct sound.
4. Filter with a smooth pair of filters that keep timing, and add.
5. Compare in the overlap. If they differ too much, warn the user.

The factor of four is a starting rule. Trial T8 tests it.

## Surfaces

Each material stores absorption and scattering at octave bands from 125 Hz to 8 kHz.
Pyroomacoustics includes a table to start from.

- The wave method needs impedance, not absorption. PFFDTD includes only a simple fitting
  routine, so we fit it and show the difference.
- Absorption tables do not contain timing (phase), so many impedances fit one table. This
  uncertainty is recorded.
- An unnamed surface is an error in our platform. PFFDTD itself would treat it as fully
  reflecting.
- Skin, clothes, and robot covers need measured or published values.

## The robot's own body

The head, ears, and body change the sound, which is how two ears reveal direction.

| Way | When |
|---|---|
| Robot's surface included in the wave grid | Low frequencies, final results |
| Response of the head alone computed once for many directions, and reused | High frequencies, moving robot |
| A measured response loaded from a SOFA file | Known heads |

SOFA is the AES69 standard for such data. Sound entering through the body itself, such as
bone vibration, needs coupling with the mechanics and comes at level 5.

## Moving robot or source

- Responses are computed at points along the path and blended between them.
- Delay changes smoothly, which produces the pitch change of a passing source.
- Points must be close: below half a wavelength at the highest wave frequency.
- For fast motion, the wave grid includes the movement directly. This comes later.

## Sources

| Source | Needed information |
|---|---|
| Recording | File, and its level at a stated distance |
| Speech or alarm | As above, with direction pattern |
| Robot's own parts | Surface vibration from the mechanics |
| Background noise | Level by frequency |

Without a stated level, results are marked "relative" and cannot be compared with hearing or
microphone limits. `94 dB` equals 1 pascal, which is the common calibration level.

## Microphone and hearing

Pressure moves a membrane, which makes a voltage, with noise and an upper limit:

```text
V = sensitivity(f) x p_ear, then noise, clipping, filter, digitiser
```

Users can play the sound at the ear, the microphone signal, and the difference.

## Settings a user sees

| Guided | Full |
|---|---|
| Quality: quick, normal, final | Highest wave frequency, cells per wavelength, grid type |
| Room temperature and humidity | Air absorption model |
| Length of echo to keep | Number of rays, reflections, ear size |
| Ears and microphones | Response files, sampling rate, filters |

## Results

Response at each ear, WAV sound, reverberation time (T60), clarity (C50, C80), level map
over the room, delay and level difference between ears, and an animated pressure wave.

What happens inside a human ear, from the ear canal to the nerve, is on the [hearing](hearing.md) page.

## Tools and their limits

| Tool | Use | Limits found |
|---|---|---|
| PFFDTD | Waves | One channel per point; reads models exported from SketchUp, so we write its input ourselves; one computer; NVIDIA GPU or CPU |
| Pyroomacoustics | Mirror sources and rays | Its documentation calls the combined ray method experimental; direction patterns are simple |
| Steam Audio | Ear responses, moving listener | Made for games, so accuracy must be tested |

Because Pyroomacoustics marks its ray method as experimental, T8 also tests Steam Audio. If
neither is accurate enough, we write our own ray method. That is realistic, since the
method is well documented.

## Failures and what the user is told

| Problem | Message or action |
|---|---|
| Not enough GPU memory | Highest frequency that fits, and the cost of using more GPUs |
| Hole in the room | Sound escapes. The hole is shown |
| Surface without data | Study stops and lists the surfaces |
| Waves and rays disagree | Warning with the frequency range |

## Tests

| Test | Compared with |
|---|---|
| Closed box, low frequencies | Exact resonance frequencies |
| One wall | Exact reflection and delay |
| Sound round an edge and round a sphere | Exact solution |
| Energy in a room with no absorption | Must stay constant |
| Reverberation time | Sabine and Eyring formulas, in a suitable room |
| Real rooms | BRAS and the pilot studio data |
| Direction from two ears | Known source direction |

## Designs

```{spec} Waves and rays joined
:id: DES-SND-001
:status: approved
:links: REQ-PHY-001, REQ-VIEW-002

Both methods produce the response from each source to each ear. They are joined so that
timing and level match where they meet, and the mismatch is reported.
```

```{spec} Sources with a known loudness
:id: DES-SND-002
:status: approved
:links: REQ-ENV-003

A recording is stored with its level at a stated distance. Without one, results are marked
as relative.
```

```{spec} From pressure to signal
:id: DES-SND-003
:status: approved
:links: REQ-VIEW-002, REQ-DEV-003

Pressure at the ear passes through a microphone model. Users can play the sound before and
after it.
```

```{spec} Acoustic surfaces
:id: DES-SND-004
:status: approved
:links: REQ-ENV-002

One set of absorption and scattering data feeds both methods. The fitted impedance and its
error are stored.
```

```{spec} Moving robot
:id: DES-SND-005
:status: approved
:links: REQ-VIEW-002, REQ-DEV-004

Responses along the path are blended, with smooth delay. The platform checks that points
are close enough.
```

Sources: [PFFDTD](https://github.com/bsxfun/pffdtd),
[Pyroomacoustics rooms](https://pyroomacoustics.readthedocs.io/en/pypi-release/pyroomacoustics.room.html),
[its material table](https://pyroomacoustics.readthedocs.io/en/pypi-release/pyroomacoustics.materials.database.html),
[Steam Audio](https://valvesoftware.github.io/steam-audio/doc/capi/index.html).
