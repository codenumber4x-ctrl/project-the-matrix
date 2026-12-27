# Flow, heat, and equation tests

Temperature, air, dust, and users' own equations.

```{needtable}
:filter: docname == "testing/cases/flow-heat-equations"
:columns: id as "Test";title as "Name";tags as "Kind, deliverable"
:style: table
:sort: id
```

```{test} Heated bar
:id: TST-FLOW-101
:status: planned
:tags: verification, D4
:links: TST-FLOW-001, REQ-PHY-001

**Do:** Let a hot bar cool from its ends.

**Compare with:** Exact series.

**Pass:** Error below 0.1 %.
```

```{test} Two bars touching
:id: TST-FLOW-102
:status: planned
:tags: verification, D4
:links: TST-FLOW-001, REQ-PHY-001

**Do:** Join two materials at different temperatures.

**Compare with:** Exact steady temperature at the joint.

**Pass:** Within 0.5 %.
```

```{test} Radiating plates
:id: TST-FLOW-103
:status: planned
:tags: verification, D4
:links: TST-FLOW-001, REQ-PHY-001

**Do:** Face two plates at 300 K and 400 K.

**Compare with:** Exact heat flow for two grey plates.

**Pass:** Within 1 %.
```

```{test} Heat of a working muscle
:id: TST-FLOW-104
:status: planned
:tags: validation, D4
:links: TST-FLOW-001, REQ-PHY-001

**Do:** Hold a contraction and record temperature.

**Compare with:** Published muscle warming.

**Pass:** Inside the published spread.
```

```{test} Flow in a pipe
:id: TST-FLOW-105
:status: planned
:tags: verification, D5
:links: TST-FLOW-001, REQ-PHY-001

**Do:** Push a slow flow through a pipe.

**Compare with:** Pressure drop, 32 μ L U / D².

**Pass:** Within 1 %.
```

```{test} Moving lid
:id: TST-FLOW-106
:status: planned
:tags: verification, D5
:links: TST-FLOW-001, REQ-PHY-001

**Do:** Drag the lid of a square box at Reynolds number 100.

**Compare with:** Ghia and others, 1982.

**Pass:** Speeds within 2 %.
```

```{test} Flow around a cylinder
:id: TST-FLOW-107
:status: planned
:tags: verification, D5
:links: TST-FLOW-001, REQ-PHY-001

**Do:** Steady flow at Reynolds number 20.

**Compare with:** Schäfer and Turek, 1996: drag 5.57 to 5.59.

**Pass:** Within 1 % of the range.
```

```{test} Warm air in a box
:id: TST-FLOW-108
:status: planned
:tags: verification, D5
:links: TST-FLOW-001, REQ-PHY-001

**Do:** Heat one side at four Rayleigh numbers, 10³ to 10⁶.

**Compare with:** de Vahl Davis, 1983: 1.118, 2.243, 4.519, 8.800.

**Pass:** Within 2 %.
```

```{test} Falling dust
:id: TST-FLOW-109
:status: planned
:tags: verification, D5
:links: TST-FLOW-001, REQ-PHY-001

**Do:** Drop a small ball in still air.

**Compare with:** Stokes settling speed.

**Pass:** Within 1 %.
```

```{test} Dust is counted
:id: TST-FLOW-110
:status: planned
:tags: verification, D5
:links: TST-FLOW-001, REQ-PHY-001

**Do:** Blow 10 000 particles past an arm.

**Compare with:** Number released.

**Pass:** Stuck, left, and floating add up exactly.
```

```{test} Heat balance of the arm
:id: TST-FLOW-111
:status: planned
:tags: integration, D5
:links: TST-FLOW-001, REQ-PHY-001

**Do:** Warm arm in moving air.

**Compare with:** Heat made, stored, and lost.

**Pass:** Difference below 1 %.
```

```{test} User's heat equation
:id: TST-EQN-101
:status: planned
:tags: verification, D4
:links: TST-EQN-001, REQ-PHY-004

**Do:** Write the heat equation, and solve a made-up exact answer on three meshes.

**Compare with:** Order 2 and order 3.

**Pass:** Within 0.1 of the order.
```

```{test} Wrong units and missing conditions
:id: TST-EQN-102
:status: planned
:tags: unit, D4
:links: TST-EQN-001, REQ-PHY-004

**Do:** Write six faulty equations.

**Compare with:** The planted mistakes.

**Pass:** All six are named before solving.
```

```{test} System of ODEs
:id: TST-EQN-103
:status: planned
:tags: verification, D1
:links: TST-EQN-001, REQ-PHY-004

**Do:** Solve muscle activation switched on and off.

**Compare with:** Exact exponential answer.

**Pass:** Error below 1e-6. Switch time within 1e-6 s.
```

```{test} Same equation in two solvers
:id: TST-EQN-104
:status: planned
:tags: cross-check, D4
:links: TST-EQN-001, REQ-PHY-004

**Do:** Solve one user equation with FEniCSx and MFEM.

**Compare with:** Each other.

**Pass:** Within 0.1 %.
```
