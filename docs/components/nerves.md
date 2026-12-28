# Nerves: from touch to muscle

A body feels, decides, and moves. This part models that loop with published human and animal
data, so sensors, a user's own computation, and muscles can be tested together.

```mermaid
flowchart LR
  A["Skin contact<br/>FEBio"] --> B["Touch nerves<br/>TouchSim"]
  C["Muscle length and force<br/>FEBio"] --> D["Spindle and<br/>tendon organ"]
  B --> E["Delay"] --> F["Your computation<br/>Python, C++, or plugin"]
  D --> E
  F --> G["Motor neurons"] --> H["Delay"] --> I["Muscle activation"] --> A
  I --> C
```

![Touch nerve window of the mockup](../../design/gui/screens/window-nerve_in-dark.webp)

*Touch nerve window in the mockup, with sample data.*

## Nerve input

| Sense | Model | Goes in | Comes out |
|---|---|---|---|
| Pressure, movement, vibration | TouchSim: SA1, RA, and PC fibres | Skin stress at each fibre | Time of every spike |
| Muscle length and speed | Muscle spindle, Mileusnic and others, 2006 | Fibre length and speed | Spikes per second |
| Muscle force | Golgi tendon organ, Lin and Crago, 2002 | Tendon force | Spikes per second |

[TouchSim](../tools/touchsim.md) treats skin as flat and elastic. FEBio computes the real
shape, so its stress can replace that stage. TouchSim allows this, but we have not tried it.

The hearing nerve has its own page, [hearing](hearing.md).

## Computation

A rule receives spikes or rates and returns a drive from 0 to 1 for each muscle.

| Kind | Use |
|---|---|
| Recorded table | Repeat a known command |
| Stretch reflex | Simple check of the whole loop |
| Python or C++ function | The user's own rule |
| Private plugin | A rule that stays on the user's computer. The platform sees only its inputs and outputs |
| Network of model neurons | Later, with [NEURON](https://nrn.readthedocs.io/) as an optional tool |

## Nerve output

A pool of motor neurons turns the drive into spikes, and spikes into muscle activation.
Values below are from [Potvin and Fuglevand, 2017](https://doi.org/10.1371/journal.pcbi.1005581).

| Value | Setting |
|---|---|
| Motor neurons in the pool | 120 |
| Drive needed by the last, compared with the first | 50 times |
| Slowest firing rate | 8 per second |
| Rise in rate with drive | 1 per second for each unit |
| Fastest rate | 35 per second for the first, 25 for the last |
| Twitch force, last compared with first | 100 times |

We write this model ourselves from the paper. `pymuscle` forbids some uses in its licence,
and MyoGen is AGPL-3.0, so neither is used.

## Limits

- TouchSim has no sliding force, no fingerprints, and no SA2 fibres. It was fitted to 17
  fibres recorded in macaque monkeys.
- The tendon organ values come from cats. Human values are less certain.
- FEBio has no delay between nerve and activation, so our device part adds it.
- Not found yet: a sourced table of human reflex delays. No value is assumed until then.

## Sources

- Touch: Saal, Delhaye, Rayhaun, and Bensmaia, 2017,
  [doi 10.1073/pnas.1704856114](https://doi.org/10.1073/pnas.1704856114)
- Spindle, as written out by [Vannucci and others, 2017](https://pmc.ncbi.nlm.nih.gov/articles/PMC5469895/)
  and [Williams and Constandinou, 2014](https://pmc.ncbi.nlm.nih.gov/articles/PMC4069835/)

## Designs

```{spec} Touch from the simulated skin
:id: DES-NRV-001
:status: approved
:links: REQ-DEV-001, REQ-DEV-002, REQ-DEV-003

Skin stress from FEBio drives the nerve part of TouchSim. TouchSim's own flat skin stays
available, so the two can be compared.
```

```{spec} Muscle and tendon senses
:id: DES-NRV-002
:status: approved
:links: REQ-DEV-001, REQ-DEV-003

Spindle and tendon organ models read fibre length, speed, and tendon force, and give spike
rates.
```

```{spec} Replaceable computation
:id: DES-NRV-003
:status: approved
:links: REQ-DEV-003, REQ-OUT-002

The rule between input and output can be a table, reflex, function, or private plugin. All
use the same inputs, outputs, and simulated time.
```

```{spec} Motor neurons drive muscle
:id: DES-NRV-004
:status: approved
:links: REQ-DEV-001, REQ-DEV-004

A motor neuron pool turns a drive into spikes and activation, with a delay set by nerve
length and speed. It can drive a whole muscle or groups of fibres.
```
