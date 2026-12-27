# Body, contact, and motion tests

Tissue, joints, and touch must follow known mechanics.

```{needtable}
:filter: docname == "testing/cases/body-and-contact"
:columns: id as "Test";title as "Name";tags as "Kind"
:style: table
:sort: id
```

```{test} Patch test
:id: TST-MECH-101
:status: approved
:tags: verification, D1
:links: TST-MECH-001, REQ-PHY-001

**Do:** Stretch and shear an irregular group of elements.

**Compare with:** Constant stress.

**Pass:** Error below 1e-6 for each element type we offer.
```

```{test} Bending a real bone
:id: TST-MECH-102
:status: approved
:tags: verification, D1
:links: TST-MECH-001, REQ-PHY-001

**Do:** Bend a femur: give every point of its surface the movement of pure bending, small enough
to stay linear.

**Compare with:** Exact movement and stress inside, which hold for any shape.

**Pass:** Within 1 % on the finest mesh.
```

```{test} Nearly incompressible bone shape
:id: TST-MECH-103
:status: approved
:tags: verification, D1
:links: TST-MECH-001, REQ-PHY-001

**Do:** Repeat the bending with a stiffness ratio near rubber, on three meshes.

**Compare with:** Exact movement and stress inside.

**Pass:** Within 2 %. No locking.
```

```{test} Ball on a flat surface
:id: TST-MECH-104
:status: planned
:tags: verification, D3
:links: TST-MECH-001, REQ-PHY-001

**Do:** Press an elastic ball on a rigid plane.

**Compare with:** Hertz: F = 4/3 E* √R d^1.5.

**Pass:** Force and contact size within 3 %.
```

```{test} Contact patch
:id: TST-MECH-105
:status: planned
:tags: verification, D3
:links: TST-MECH-001, REQ-PHY-001

**Do:** Press two blocks together with meshes that do not match.

**Compare with:** Constant pressure.

**Pass:** Within 1 %.
```

```{test} Sliding with friction
:id: TST-MECH-106
:status: planned
:tags: verification, D3
:links: TST-MECH-001, REQ-PHY-001

**Do:** Slide a block down a slope.

**Compare with:** a = g (sin θ - μ cos θ).

**Pass:** Within 1 %. It stays still below the friction angle.
```

```{test} Soft skin and hard object
:id: TST-MECH-107
:status: planned
:tags: validation, D3
:links: TST-MECH-001, REQ-PHY-001

**Do:** Press a fingertip against a plate.

**Compare with:** Published contact size and force.

**Pass:** Inside the published spread.
```

```{test} Pendulum
:id: TST-MECH-108
:status: planned
:tags: verification, D2
:links: TST-MECH-001, REQ-PHY-001

**Do:** Swing a rod from 60 degrees.

**Compare with:** Exact period.

**Pass:** Within 0.1 %.
```

```{test} Spinning body
:id: TST-MECH-109
:status: planned
:tags: verification, D2
:links: TST-MECH-001, REQ-PHY-001

**Do:** Spin a body with three different inertias for 60 s.

**Compare with:** Constant energy and angular momentum.

**Pass:** Drift below 0.1 %.
```

```{test} Flexible crank
:id: TST-MECH-110
:status: planned
:tags: verification, D2
:links: TST-MECH-001, REQ-PHY-001

**Do:** Drive a slider with a bending rod.

**Compare with:** Published benchmark.

**Pass:** Within 2 %.
```

```{test} Vibration of a beam
:id: TST-MECH-111
:status: planned
:tags: verification, D2
:links: TST-MECH-001, REQ-PHY-001

**Do:** Find the first five tones of a clamped beam.

**Compare with:** Exact beam values.

**Pass:** Within 1 %.
```

```{test} Two solvers agree
:id: TST-MECH-112
:status: planned
:tags: cross-check, D2
:links: TST-MECH-001, REQ-PHY-001, REQ-PHY-003

**Do:** Solve the same block, beam, and contact in FEBio and MOOSE.

**Compare with:** Each other.

**Pass:** Within 2 %.
```

```{test} Rigid, simple, and full detail
:id: TST-MECH-113
:status: planned
:tags: integration, D2
:links: TST-MECH-001, REQ-PHY-001, REQ-PHY-003

**Do:** Switch one bone between rigid and flexible.

**Compare with:** The flexible answer with a very stiff bone.

**Pass:** Within 1 %. Nothing else in the project changes.
```

```{test} Elbow lifts a weight
:id: TST-MECH-114
:status: planned
:tags: validation, D2
:links: TST-MECH-001, REQ-PHY-001, REQ-DEV-004

**Do:** Hold 20 N with the elbow at 90 degrees.

**Compare with:** Muscle force from the balance of turning forces, and published lever arms.

**Pass:** Within 5 % of the balance.
```

```{test} Material limits
:id: TST-MAT-101
:status: approved
:tags: unit, D1
:links: TST-MAT-001, REQ-ENV-002

**Do:** Use a material outside its stated range.

**Compare with:** The range in its file.

**Pass:** A warning names the material, value, and place.
```

```{test} Stable material curves
:id: TST-MAT-102
:status: approved
:tags: verification, D1
:links: TST-MAT-001, REQ-PHY-001

**Do:** Pull, press, and shear one element of each material over its range.

**Compare with:** Rising force with rising stretch.

**Pass:** Unstable ranges are found and shown.
```

```{test} Wear of a sliding block
:id: TST-MAT-103
:status: planned
:tags: verification, D4
:links: TST-MAT-001, REQ-PHY-001

**Do:** Slide a block for a set distance.

**Compare with:** Archard: volume = K F s / H.

**Pass:** Within 1 %.
```
