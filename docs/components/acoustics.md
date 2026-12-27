# Sound

**Goal:** given a sound in a place, compute what reaches each of the robot's sensors.

```mermaid
flowchart LR
  A[Source: recording or vibrating part] --> B[Room and robot body]
  B --> C[Low frequencies: waves]
  B --> D[High frequencies: rays]
  C --> E[Join]
  D --> E
  E --> F[Pressure at the ear]
  F --> G[Microphone model]
  G --> H[Voltage, WAV, plots]
```

## Why two methods

Waves bend around objects and are accurate at low frequencies. Their cost rises roughly
with the fourth power of frequency. For a 60 cubic metre room with ten cells per
wavelength:

| Highest frequency | Grid cells |
|---|---|
| 2 kHz | About 12 million |
| 20 kHz | About 12 billion |

Rays handle high frequencies cheaply but miss low-frequency effects. The frequency where
they join depends on the room and the computer. Trial T8 decides how it is chosen.

## What is modelled

- Reflection, absorption, and scattering at surfaces, by frequency
- The robot's head and body blocking and reflecting sound
- Loss in air, which depends on temperature and humidity
- Sound made by the robot's own moving parts, from its surface vibration
- A moving robot, in small steps while its speed is far below the speed of sound

**Later:** sound carried by strong wind, and sound made by air flow itself.

## Tools

PFFDTD for waves, Pyroomacoustics for rays. Steam Audio is an alternative for moving
listeners. Joining the methods is our work.

## Designs

```{spec} Waves and rays joined
:id: DES-SND-001
:status: proposed
:links: REQ-PHY-001, REQ-VIEW-002

Both methods produce the response from each source to each ear. They are joined so that
timing and level match where they meet.
```

```{spec} Sources with a known loudness
:id: DES-SND-002
:status: proposed
:links: REQ-ENV-003

A recording is stored with its level at a stated distance. Without one, results are marked
as relative.
```

```{spec} From pressure to signal
:id: DES-SND-003
:status: proposed
:links: REQ-VIEW-002, REQ-DEV-003

Pressure at the ear passes through a microphone model. Users can play the sound before and
after it.
```
