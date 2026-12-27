# World view

The robot moves through a realistic room or street, one step at a time. It sees, hears, and
feels its surroundings, and its muscles react. The user watches both the world and the
inside of the body.

It joins parts planned elsewhere: [scenes](scene-openusd.md), [body mechanics](mechanics.md),
[light](light-and-rendering.md), [sound](acoustics.md), and [nerves](nerves.md).

![World page of the mockup](../../design/gui/screens/world-normal-dark.webp)

*World page in the mockup, with sample data.*

## Two views of one run

| | Results page | World page |
|---|---|---|
| Question | What happened inside, and how large was it? | What is the robot doing, and what does it sense? |
| Shows | Slices, flow lines, plots, values | Whole scene, eye and ear windows, commands |
| Best for | Single runs and large simulations | Behaviour in a place |
| Drawn by | ParaView | ParaView for moving around, Mitsuba 3 for realistic pictures |

Both read the same saved run and share its time. A value read in one is the value in the
other.

## One step

```mermaid
flowchart LR
  W[World at this moment] --> E[Eye: picture]
  W --> H[Ear: sound]
  W --> T[Skin and muscle senses]
  E --> R[User's rule]
  H --> R
  T --> R
  R --> M[Nerve delay, then muscle command]
  M --> B[Body, contact, air, and heat move on]
  B --> S[Save the moment]
  S --> W
```

| Part | Runs | Reason |
|---|---|---|
| Body and contact | Own small steps, often below 1 ms | Contact changes quickly |
| Touch and muscle senses | Every 1 ms at first | Nerve models need it |
| Ear | In blocks of sound | Sound keeps going between pictures |
| Eye | At the camera's rate, 25 per second at first | A camera works this way |
| User's rule | Whenever a new input arrives, or at a fixed rate | The user chooses |

These rates are starting values, and all can be changed.

**Order in time.** A sense gives its signal only after its own delay: exposure and reading
time for an eye, distance divided by the speed of sound for an ear, nerve length for touch.
The rule can never use something that has not yet arrived. The engine checks this with a time
stamp on every signal.

**Not real time.** Simulated time waits for the slowest part. The page shows how long one
simulated second takes.

## Control

| Action | Effect |
|---|---|
| Step | Moves on by one eye picture, or a chosen time |
| Run until | Stops at a time, contact, sound, or the user's own condition |
| Back | Opens an earlier saved moment |
| Change and continue | Starts a new branch from there. The old run stays |
| Drive by hand | Sends commands with keys or sliders, and records them |

From the terminal: `matrix world walk --step 0.04`, `matrix world walk --until contact`, and
`matrix world walk --from 1.2s`.

## Large scenes

A whole street cannot be solved with the detail of a fingertip. Each object has a detail
level, and the user sees which one is used:

| Zone | Body and objects | Air and heat | Sound | Light |
|---|---|---|---|---|
| Touching the robot | Flexible, full FEA | Solved in 3D | Waves and rays | Full detail |
| Near, a few metres | Flexible or rigid, as chosen | Solved in 3D, wider mesh | Waves at low, rays at high frequency | Full detail |
| Far | Moves along a given path | Given wind and temperature | Rays | Simpler shapes |

- Zones move with the robot. An object is brought to full detail before contact, not at it.
- A change of zone must keep mass, speed, and position. The difference it causes is recorded.
- Shapes are loaded from OpenUSD when needed, so memory depends on the near zone.
- Repeated objects, such as windows and trees, are stored once.
- Outdoors, sound escapes to the sky. The first choice is rays with an open top. Whether
  this is good enough is asked in trial T12.

## Sound while moving

The path from each source to each ear is found again when the robot or source has moved
by more than a chosen distance. Between these, the paths are blended. Moving sources also
need the change of pitch, for a source moving straight towards the ear:

$$ f_{heard} = \frac{f}{1 - v / c} $$

where $f$ is the source's frequency, $v$ its speed, and $c$ the speed of sound. This is one
of the tests, because blending alone does not guarantee it.

## Honest pictures

| Kind | Made by | May the robot use it? | Label |
|---|---|---|---|
| Quick view | ParaView | No | "Quick view" |
| Realistic picture for people | Mitsuba 3, noise may be removed | No | "Picture" |
| Eye picture | Mitsuba 3 and the camera model, noise kept | Yes | "Measurement" |

If an eye picture is too slow, the user lowers its size or rays. The program never swaps in
a quick view without asking.

## What it costs

One street picture for a robot eye, 320 by 240 with 64 rays per point, took 1.2 to
1.7 s with Mitsuba 3 on a computer with 4 cores. At 25 pictures per second, that is 30 to
40 s for each simulated second and eye. A graphics card should be faster, but we have not measured it. The
body, air, and sound come on top. The [resource check](../architecture/jobs-and-clusters.md)
measures one step of each part, then shows the estimate before a run.

## What can go wrong

| Problem | What the user sees |
|---|---|
| One sense stops, such as the renderer | The world pauses at the last whole step and names the tool |
| The rule gives no answer, or an impossible one | Pause, with the value and its limit |
| Robot leaves the detailed zone or the scene | Warning before it happens |
| An object has no physical material | Listed before the run. It can be seen but not touched |
| Reaction depends on step size | A repeat with half the step shows it, as in every study |

## Limits

- The rule is the user's. We give simple reflexes and examples, not an artificial
  intelligence that walks or understands a street.
- People, traffic, and weather follow given paths at first.
- A whole body with full detail in a street needs a cluster.
- Our sample body is an arm on a stand. A walking body comes with deliverable 6.

## Designs

```{spec} One stepping loop for body and senses
:id: DES-WLD-001
:status: proposed
:links: REQ-WLD-001, REQ-WLD-002, REQ-DEV-003

The engine moves body, surroundings, senses, and the user's rule forward together. Each has
its own rate, and each signal carries the time at which it becomes available.
```

```{spec} Two views share one run
:id: DES-WLD-002
:status: proposed
:links: REQ-WLD-001, REQ-VIEW-001

World and Results read the same saved run and the same moment. Choosing a part or time in one
chooses it in the other.
```

```{spec} Branch from a saved moment
:id: DES-WLD-003
:status: proposed
:links: REQ-WLD-001, REQ-RUN-004

A saved moment holds the state of the body, senses, rule, and random numbers. Continuing from
it without a change gives the same run. A change starts a new branch.
```

```{spec} Detail follows the robot
:id: DES-WLD-004
:status: proposed
:links: REQ-WLD-003, REQ-ENV-001, REQ-RUN-002

Touching, near, and far zones use different detail for each physics. The zones move with the
robot, are shown in the view, and report the error found when one changes.
```

```{spec} Only measurements reach the robot
:id: DES-WLD-005
:status: proposed
:links: REQ-WLD-002, REQ-VIEW-003

The rule receives eye and ear signals only from the camera and microphone models. Quick views
and cleaned pictures are marked, and are refused as inputs.
```
