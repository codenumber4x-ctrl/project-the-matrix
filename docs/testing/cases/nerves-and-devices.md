# Nerve and device tests

Touch, computation, and motor neurons are tested alone, then as a loop.

```{needtable}
:filter: docname == "testing/cases/nerves-and-devices"
:columns: id as "Test";title as "Name";tags as "Kind, deliverable"
:style: table
:sort: id
```

```{test} TouchSim's own tests
:id: TST-NRV-101
:status: planned
:tags: contract, D3
:links: TST-NRV-001, REQ-DEV-001

**Do:** Run the 55 tests that come with TouchSim.

**Compare with:** Its stored answers.

**Pass:** All pass.
```

```{test} Vibration reaches the right fibres
:id: TST-NRV-102
:status: planned
:tags: verification, D3
:links: TST-NRV-001, REQ-DEV-001

**Do:** Vibrate a fingertip at 200 Hz, 20 µm, for 0.5 s, without noise.

**Compare with:** One PC spike for each cycle.

**Pass:** PC 100 spikes. SA1 and RA 0.
```

```{test} Fibre density
:id: TST-NRV-103
:status: planned
:tags: unit, D3
:links: TST-NRV-001, REQ-DEV-002

**Do:** Place fibres on a fingertip and on the palm.

**Compare with:** TouchSim's stated density for each region.

**Pass:** Within 5 % on average over 20 placements.
```

```{test} FEBio skin against flat skin
:id: TST-NRV-104
:status: planned
:tags: cross-check, D3
:links: TST-NRV-001, REQ-DEV-003

**Do:** Press a flat, elastic block in FEBio, and in TouchSim.

**Compare with:** TouchSim's stress at each fibre.

**Pass:** Stress within 5 %. Spike count within 1.
```

```{test} Touch against recordings
:id: TST-NRV-105
:status: planned
:tags: validation, D3
:links: TST-NRV-001, REQ-DEV-003

**Do:** Repeat published presses and vibrations.

**Compare with:** Published nerve recordings.

**Pass:** At least the fit that the authors report, 0.85.
```

```{test} Warning when sliding
:id: TST-NRV-106
:status: planned
:tags: unit, D3
:links: TST-NRV-001, REQ-RUN-005

**Do:** Slide the finger along an object.

**Compare with:** TouchSim's stated limits.

**Pass:** The result is marked as outside the model.
```

```{test} Tendon organ
:id: TST-NRV-107
:status: planned
:tags: verification, D3
:links: TST-NRV-002, REQ-DEV-001

**Do:** Apply steady forces of 0, 4, and 20 N.

**Compare with:** 60 ln(F / 4 + 1): 0, 41.6, and 107.5 spikes per second.

**Pass:** Within 0.1.
```

```{test} Muscle spindle
:id: TST-NRV-108
:status: planned
:tags: verification, D3
:links: TST-NRV-002, REQ-DEV-001

**Do:** Stretch at three speeds, then hold.

**Compare with:** Curves published with the model.

**Pass:** Peak and steady rate within 5 %.
```

```{test} Order of motor neurons
:id: TST-NRV-109
:status: planned
:tags: verification, D3
:links: TST-NRV-004, REQ-DEV-001

**Do:** Raise the drive from 0 to 67 units.

**Compare with:** Potvin and Fuglevand: the last joins at 74.6 % of the largest drive.

**Pass:** Small ones always first. Last one within 0.1 %.
```

```{test} Firing rate and tiring
:id: TST-NRV-110
:status: planned
:tags: verification, D3
:links: TST-NRV-004, REQ-DEV-001

**Do:** Give neuron 60 a drive of 20 units, and hold for 15 s.

**Compare with:** The paper's worked example: 21.04, then 20.43 spikes per second.

**Pass:** Within 0.01.
```

```{test} Holding time of the pool
:id: TST-NRV-111
:status: planned
:tags: cross-check, D4
:links: TST-NRV-004, REQ-PHY-001

**Do:** Hold 20 % of full force until it fails.

**Compare with:** The paper's result, 511.5 s.

**Pass:** Within 1 %.
```

```{test} Delay is exact
:id: TST-NRV-112
:status: planned
:tags: unit, D3
:links: TST-NRV-003, TST-NRV-004, REQ-DEV-003

**Do:** Send one spike through nerves of three lengths.

**Compare with:** Length divided by speed, plus the rule's delay.

**Pass:** Within one time step, at any solver step size.
```

```{test} Same loop with three kinds of rule
:id: TST-NRV-113
:status: planned
:tags: integration, D3
:links: TST-NRV-003, REQ-DEV-003

**Do:** Write one simple reflex in Python, in C++, and as a plugin.

**Compare with:** Each other.

**Pass:** Identical commands.
```

```{test} Private rule stays private
:id: TST-NRV-114
:status: planned
:tags: security, D3
:links: TST-NRV-003, REQ-OUT-002

**Do:** Export, report, and package a study that uses a private rule.

**Compare with:** A search for its name, code, and values.

**Pass:** None found. The export says that something was left out.
```

```{test} Stretch reflex
:id: TST-NRV-115
:status: planned
:tags: integration, D3
:links: TST-NRV-003, REQ-DEV-004

**Do:** Pull the forearm suddenly, with the reflex on and off.

**Compare with:** Movement without the reflex.

**Pass:** Muscle force rises only after the full delay. Movement is smaller.
```

```{test} Lost and late signals
:id: TST-NRV-116
:status: planned
:tags: failure, D3
:links: TST-NRV-003, REQ-DEV-003

**Do:** Drop 1 % of spikes, add 10 ms, and stop one sensor.

**Compare with:** The settings.

**Pass:** Counts match the settings. The run stays stable or is stopped with a reason.
```

```{test} Resistor and capacitor
:id: TST-DEV-101
:status: planned
:tags: verification, D3
:links: TST-DEV-001, REQ-DEV-001

**Do:** Charge a capacitor through a resistor.

**Compare with:** V (1 - exp(-t / RC)).

**Pass:** Error below 1e-6.
```

```{test} Whole touch circuit
:id: TST-DEV-102
:status: planned
:tags: integration, D3
:links: TST-DEV-001, REQ-DEV-003

**Do:** Press the skin, and view each stage.

**Compare with:** Each stage calculated alone.

**Pass:** Within 0.1 %.
```

```{test} Painted density
:id: TST-DEV-103
:status: planned
:tags: unit, D3
:links: TST-DEV-001, REQ-DEV-002

**Do:** Paint 1 to 4 sensors per cm² on a curved surface.

**Compare with:** Density added up over the area.

**Pass:** Within 2 %. Each stays on its place when skin stretches.
```

```{test} Controller timing
:id: TST-DEV-104
:status: planned
:tags: integration, D3
:links: TST-DEV-001, REQ-DEV-003

**Do:** Run a 1 ms rule while the solver step changes from 0.1 to 5 ms.

**Compare with:** A table of exact call times.

**Pass:** Every call at the right time.
```

```{test} New device without changing the platform
:id: TST-DEV-105
:status: planned
:tags: contract, D3
:links: TST-DEV-001, REQ-DEV-001

**Do:** Add a sensor as a plugin with its own formula.

**Compare with:** The formula.

**Pass:** It appears in the window, command line, and Python.
```

```{test} Recorded and driven motion
:id: TST-DEV-106
:status: planned
:tags: integration, D2
:links: TST-DEV-001, REQ-DEV-004

**Do:** Record a driven lift, then play it back as given motion.

**Compare with:** Joint force of the driven run.

**Pass:** Within 2 %.
```
