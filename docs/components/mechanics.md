# Flexible multibody mechanics, muscle, and contact

![Physics page of the mockup](../../design/gui/screens/physics-normal-dark.webp)

*Physics page in the mockup, with sample data.*

## The equation

```text
M(q) q'' + f_internal(q, q', T) + G^T lambda
    = f_actuator + f_contact + f_fluid + f_external
```

`q` is position and deformation, `T` is temperature, and `lambda` holds the forces in the
joints. Actuators, contact, fluid, and heat all enter through this one equation.

## Detail for each part

| Level | What it gives | Typical use |
|---|---|---|
| Rigid | Motion and total forces | Instrument box |
| Reduced flexible | Bending and vibration, cheaply | Long bones, frames |
| Full FEM | Stress and deformation everywhere | Hand, skin, muscle |

## Connections

| Level | Example: an elbow |
|---|---|
| Ideal | A perfect hinge |
| Compliant | A hinge with stiffness, friction, and play |
| Resolved | Real surfaces in contact, held by ligaments |

## Muscle

| Level | Model | Gives |
|---|---|---|
| H1 | Hill-type line muscle with tendon | Force, length, speed. For the whole body |
| H2 | 3D tissue with active fibres | Shape, bulging, stress, contact |
| H3 | Cross-bridge (Huxley) model | Force from the binding inside muscle |

```text
Activation:  da/dt = (u - a) / tau(u, a)
H1:  F0 [a fL(l) fV(v) + f_passive(l) + beta v] cos(alpha) = F0 f_tendon(lt)
H2:  P = dPsi_passive/dF + (s0 a fL fV / lambda_f) F m0 (x) m0
H3:  dn/dt + v dn/dx = f(x)(1 - n) - g(x) n
```

`u` is the command and `a` the activation, both from 0 to 1. `F0` is the largest force.
`fL` and `fV` are the effects of length and speed. In H2, `m0` is the fibre direction and
`lambda_f` its stretch. H1 and H2 must agree on simple tests.

A private actuator replaces any of these through a plugin. How commands reach the muscle is
described in [devices](devices.md).

## Kinds of mechanical study

| Study | Answers | Output |
|---|---|---|
| Static | How far does it bend, and how strong is the stress? | Stress, deformation |
| Natural vibration | At which frequencies does it shake? | Frequencies and shapes |
| Steady vibration | How strongly does it shake when driven? | Movement by frequency |
| Dynamic, slow | Motion with changing forces | Everything through time |
| Impact | What happens in the first milliseconds? | Peak stress and contact force |
| Buckling | At what load does it suddenly fold? | Load and shape |

Natural vibration also gives the reduced flexible parts and the sound a part makes. It uses
SLEPc, which works with FEniCSx, or Chrono's own tools.

## Contact

The result must be pressure and sliding force over the surface through time, not one force
at a point. Impact sets the cost: with 1 mm elements, a step-by-step (explicit) solver
needs steps near 0.2 microseconds for steel and 0.7 for soft tissue. Implicit solvers take
larger, slower steps.

## Which solver

| Job | Solver | Known gap |
|---|---|---|
| Tissue and contact, one computer | FEBio | Size limited to one computer |
| Whole body, simplified | Chrono | We add muscles |
| Structures and fluid-structure | Kratos | No contact across computers |
| Contact across many computers | MOOSE, if trial T5 passes | Not confirmed |
| A second answer for checking | Kratos or MOOSE against FEBio | Same materials needed in both |

FEBio's source lists the materials this needs: neo-Hookean, Mooney-Rivlin, Ogden,
Holzapfel-Gasser-Ogden, fibre families, active contraction, viscoelastic, damage,
plasticity, and growth. It also has contact, rigid joints, and an explicit solver.

## Designs

```{spec} Detail chosen per part and per study
:id: DES-MECH-001
:status: proposed
:links: REQ-PHY-001, REQ-PHY-003

A part keeps all its representations. A study chooses one. Changing it does not change the
robot.
```

```{spec} Three muscle levels behind one interface
:id: DES-MECH-002
:status: proposed
:links: REQ-PHY-001, REQ-DEV-004

All levels take a command from 0 to 1 and return force or active stress, length, speed,
and heat.
```

```{spec} Contact as a field
:id: DES-MECH-003
:status: proposed
:links: REQ-PHY-001

Contact results are stored as pressure and sliding stress over each surface at each saved
time, with the total force as a check.
```

```{spec} A solver for each scale
:id: DES-MECH-004
:status: proposed
:links: REQ-PHY-003, REQ-RUN-003

Motion from the whole-body model drives detailed models of chosen regions. The same
material is tested in each solver that offers it.
```

```{spec} Vibration studies
:id: DES-MECH-005
:status: proposed
:links: REQ-PHY-001

Frequencies and shapes can be computed for a part or the whole robot, around a loaded
position, and reused for reduced models and sound.
```
