# Sound, light, and scene tests

What the robot hears and sees, and how it is shown.

```{needtable}
:filter: docname == "testing/cases/sound-and-light"
:columns: id as "Test";title as "Name";tags as "Kind, deliverable"
:style: table
:sort: id
```

```{test} Tones of a closed box
:id: TST-SND-101
:status: planned
:tags: verification, D5
:links: TST-SND-001, REQ-PHY-001

**Do:** Excite a hard box of 2.4 by 1.7 by 1.3 m at 20 °C.

**Compare with:** Exact tones: 71.5, 100.9, and 123.7 Hz.

**Pass:** Within 0.5 %.
```

```{test} Tones in warm air
:id: TST-SND-102
:status: planned
:tags: verification, D5
:links: TST-SND-001, REQ-PHY-001

**Do:** Repeat the box at 0 °C and 35 °C.

**Compare with:** Exact tones for each temperature.

**Pass:** Within 0.5 %.
```

```{test} Arrival times
:id: TST-SND-103
:status: planned
:tags: verification, D5
:links: TST-SND-001, REQ-VIEW-002

**Do:** Clap once in a box, and listen at one point.

**Compare with:** Distance to each mirror image, divided by the speed of sound.

**Pass:** Within one sample.
```

```{test} Loudness and distance
:id: TST-SND-104
:status: planned
:tags: verification, D5
:links: TST-SND-001, REQ-ENV-003

**Do:** Play a source of 75 dB at 1 m in open air, and listen at 2 and 4 m.

**Compare with:** 69.0 and 63.0 dB, without loss in air.

**Pass:** Within 0.2 dB.
```

```{test} Echo time
:id: TST-SND-105
:status: planned
:tags: verification, D5
:links: TST-SND-001, REQ-VIEW-002

**Do:** Room with even absorption and scattering.

**Compare with:** Eyring's formula.

**Pass:** Within 10 %.
```

```{test} Waves meet rays
:id: TST-SND-106
:status: planned
:tags: cross-check, D5
:links: TST-SND-001, REQ-VIEW-002

**Do:** Compare both methods around the joining frequency.

**Compare with:** Each other.

**Pass:** Within 1 dB, averaged in thirds of an octave.
```

```{test} Surface without sound data
:id: TST-SND-107
:status: planned
:tags: unit, D5
:links: TST-SND-001, REQ-ENV-002

**Do:** Leave one wall without absorption.

**Compare with:** The wall's name.

**Pass:** The study is refused, and the wall is named.
```

```{test} Measured rooms
:id: TST-SND-108
:status: planned
:tags: validation, D5
:links: TST-SND-001, REQ-VIEW-002

**Do:** Repeat three BRAS scenes.

**Compare with:** BRAS recordings with their uncertainty.

**Pass:** Inside the uncertainty from 250 Hz to 4 kHz.
```

```{test} From air to signal
:id: TST-SND-109
:status: planned
:tags: integration, D5
:links: TST-SND-001, REQ-DEV-003, REQ-VIEW-002

**Do:** Send a tone through the microphone model.

**Compare with:** Its stated sensitivity.

**Pass:** Within 0.1 dB. Too loud a tone is marked as cut off.
```

```{test} Light is conserved
:id: TST-LGT-101
:status: planned
:tags: verification, D5
:links: TST-LGT-001, REQ-PHY-001

**Do:** Put each white material in even light.

**Compare with:** The same light everywhere.

**Pass:** Average within 1 %.
```

```{test} Lamp and distance
:id: TST-LGT-102
:status: planned
:tags: verification, D5
:links: TST-LGT-001, REQ-VIEW-004

**Do:** Light a plate from 1, 2, and 4 m.

**Compare with:** Inverse square law.

**Pass:** Within 1 %.
```

```{test} Lens focus
:id: TST-LGT-103
:status: planned
:tags: verification, D5
:links: TST-LGT-001, REQ-VIEW-003

**Do:** Trace a thin and a thick lens.

**Compare with:** Lens formula: 50.0 and 50.85 mm.

**Pass:** Error below 1e-6.
```

```{test} Camera noise
:id: TST-LGT-104
:status: planned
:tags: verification, D5
:links: TST-LGT-001, REQ-VIEW-003

**Do:** Take 1 000 pictures of an even grey card.

**Compare with:** The camera model's noise.

**Pass:** Within 3 % at five brightness levels.
```

```{test} Change of lens changes the picture
:id: TST-LGT-105
:status: planned
:tags: integration, D5
:links: TST-LGT-001, REQ-VIEW-003

**Do:** Swap the lens of the robot's eye.

**Compare with:** Calculated size and blur of a test chart.

**Pass:** Within one pixel.
```

```{test} Render a finished study
:id: TST-LGT-106
:status: planned
:tags: integration, D5
:links: TST-LGT-001, REQ-VIEW-004

**Do:** Render a bent arm at three moments.

**Compare with:** Outline from the 3D view.

**Pass:** Within one pixel. The scene is not built again.
```

```{test} Two rooms, one robot
:id: TST-USD-101
:status: planned
:tags: integration, D5
:links: TST-USD-001, REQ-ENV-001

**Do:** Place the same robot in two scenes with different units and up directions.

**Compare with:** Its known size and position.

**Pass:** Error below 1e-6 m.
```

```{test} Through Blender and back
:id: TST-USD-102
:status: planned
:tags: integration, D5
:links: TST-USD-001, REQ-IMP-002

**Do:** Open a scene in Blender, move one chair, and return.

**Compare with:** The scene before.

**Pass:** Only the chair changes. Physics data is kept.
```

```{test} Surface follows the body
:id: TST-USD-103
:status: planned
:tags: verification, D2
:links: TST-USD-001, REQ-VIEW-001

**Do:** Show a known deformation at 25 moments.

**Compare with:** The solver's points.

**Pass:** Equal to stored precision.
```

```{test} Missing surface values
:id: TST-USD-104
:status: planned
:tags: unit, D5
:links: TST-USD-001, REQ-ENV-002

**Do:** Remove friction from one table.

**Compare with:** The table's name.

**Pass:** The contact study is refused, and the table is named.
```
