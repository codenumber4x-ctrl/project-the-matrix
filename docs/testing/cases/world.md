# World view tests

The robot steps through a place and reacts to what it senses. See
[World view](../../components/world-view.md).

```{needtable}
:filter: docname == "testing/cases/world"
:columns: id as "Test";title as "Name";tags as "Kind"
:style: table
:sort: id
```

```{test} The same walk twice
:id: TST-WLD-101
:status: planned
:tags: integration, D5
:links: TST-WLD-001, REQ-WLD-001

**Do:** Run one room study twice with the same rule and random numbers.

**Compare with:** Each other.

**Pass:** Body positions agree within the study's limit. Eye pictures and commands are identical.
```

```{test} Light to muscle delay
:id: TST-WLD-102
:status: planned
:tags: verification, D5
:links: TST-WLD-001, REQ-WLD-002

**Do:** Switch on a lamp. The rule raises activation when the picture gets brighter.

**Compare with:** Exposure, reading, rule, and nerve delays, added by hand.

**Pass:** The command starts within one step of the sum, and never earlier.
```

```{test} Sound to muscle delay
:id: TST-WLD-103
:status: planned
:tags: verification, D5
:links: TST-WLD-001, REQ-WLD-002

**Do:** Make a click at 1, 2, and 3 m. The rule reacts to the first sound.

**Compare with:** Distance divided by the speed of sound, plus the set delays.

**Pass:** Within one sound block.
```

```{test} Loop with a delay
:id: TST-WLD-104
:status: planned
:tags: verification, D5
:links: TST-WLD-001, REQ-WLD-002

**Do:** Move a point towards a target at a speed of gain times distance, seen with a fixed delay. Raise the gain slowly.

**Compare with:** The exact limit: it stays stable while gain times delay is below π/2.

**Pass:** The change from stable to unstable is found within 2 %.
```

```{test} Go back and continue
:id: TST-WLD-105
:status: planned
:tags: integration, D5
:links: TST-WLD-001, REQ-WLD-001, REQ-RUN-004

**Do:** Stop halfway, reopen the saved moment, and continue without a change.

**Compare with:** The run without a stop.

**Pass:** Same result as in the first test of this page.
```

```{test} Change of detail
:id: TST-WLD-106
:status: planned
:tags: verification, D5
:links: TST-WLD-001, REQ-WLD-003

**Do:** Slide a block from the far zone to the hand.

**Compare with:** The same run with full detail everywhere.

**Pass:** Mass, speed, and position are kept at each change. Contact force differs by less than 2 %.
```

```{test} No quick view reaches the robot
:id: TST-WLD-107
:status: planned
:tags: contract, D5
:links: TST-WLD-001, REQ-WLD-002, REQ-VIEW-003

**Do:** Offer the rule a quick view and a cleaned picture.

**Compare with:** The list of allowed inputs.

**Pass:** Both are refused, with the reason.
```

```{test} World and Results agree
:id: TST-WLD-108
:status: planned
:tags: integration, D5
:links: TST-WLD-001, REQ-WLD-001

**Do:** Read time, position, and skin temperature at one point on both pages.

**Compare with:** Each other.

**Pass:** Identical values.
```

```{test} One sense stops
:id: TST-WLD-109
:status: planned
:tags: failure, D5
:links: TST-WLD-001, REQ-WLD-002, REQ-RUN-005

**Do:** End the renderer during a run. Start it again and continue.

**Compare with:** The run without the failure.

**Pass:** The world pauses at a whole step and names the tool. The final results agree.
```

```{test} Street within its estimate
:id: TST-WLD-110
:status: planned
:tags: performance, D6
:links: TST-WLD-001, REQ-WLD-003, REQ-RUN-002

**Do:** Load a street of 200 m and step the robot along it.

**Compare with:** The estimate shown before the run.

**Pass:** Memory stays within 20 % of the estimate. Eye pictures change by less than their own noise when a far shape becomes simpler.
```

```{test} Sound in the open
:id: TST-WLD-111
:status: planned
:tags: verification, D6
:links: TST-WLD-001, REQ-WLD-003, REQ-ENV-003

**Do:** Place a source on open ground that absorbs all sound, then add one hard wall.

**Compare with:** The level falls by 6.02 dB when distance doubles. The echo arrives by its mirror path.

**Pass:** Level within 0.5 dB. Echo within one sound sample.
```

```{test} Pitch of a passing car
:id: TST-WLD-112
:status: planned
:tags: verification, D6
:links: TST-WLD-001, REQ-WLD-002

**Do:** Move a steady tone past the ear in a straight line.

**Compare with:** The exact pitch at each moment, from speed and position when the sound left.

**Pass:** Within 0.5 %, with no clicks where sound paths are blended.
```
