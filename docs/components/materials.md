# Material library, fatigue, and wear

![Material library window of the mockup](../../design/gui/screens/window-library-dark.webp)

*Material library window in the mockup, with sample data.*

## One material, many properties

```yaml
name: muscle_active
version: 3
density: {value: 1060 kg/m^3, source: doi-or-link, uncertainty: 2%}
mechanical:
  model: transversely_isotropic_active
  parameters: {}        # each with unit, source, and uncertainty
thermal: {conductivity: 0.5 W/(m K), heat_capacity: 3500 J/(kg K)}
optical: {file: muscle.spectral}
acoustic: missing
valid_for: {temperature: [15 C, 45 C], strain: [-0.3, 0.6]}
```

The numbers above show the format and are not approved values.

- A study asks only for the properties it needs, and lists any that are missing.
- Using a material outside `valid_for` gives a warning on the results.
- Values are copied into each run, so later changes do not alter old results.
- Private materials are marked and left out of exports by default.
- The editor stretches one element and plots the result, so mistakes show early.

## Muscle fatigue

Muscle units are resting (`MR`), active (`MA`), or fatigued (`MF`), and together make 100%:

```text
dMR/dt = -C + R' MF
dMA/dt =  C - F MA
dMF/dt =  F MA - R' MF
R' = R while working,  R x r while resting
```

`C` is the recruitment that follows the command. `F` is the fatigue rate and `R` the
recovery rate. Published general values are F = 0.0097, R = 0.00091, and r = 15, with other
values for the elbow, knee, ankle, and grip. Their time unit is checked against the original
paper before use.

`MA` limits the activation in all three muscle levels. The same three-state form can be
fitted to other actuators that weaken with use.

**Test:** hold a constant force until failure, and repeat work and rest, against published
curves.

## Muscle heat

Heat comes from activation, holding, shortening, and mechanical losses. It enters the heat
equation as a source inside the muscle. Energy in must equal work plus heat. The specific
published model is chosen in stage 6.

## Wear, fatigue of parts, and fracture

| Effect | First model | Advanced | Source |
|---|---|---|---|
| Wear of joints and covers | Archard: `volume = k x force x distance / hardness` | Surface shape updated as it wears | Our tool, using contact results |
| Fatigue of metal parts | Stress against number of cycles | Crack growth | Our post-processing |
| Damage in soft tissue | FEBio damage materials | FEBio reactive fatigue materials | FEBio |
| Fracture | Stress limit reached | Crack grows through the part | Tested later. MOOSE has an XFEM module for cracks |

Wear and fatigue happen over far longer times than one study, so a short study is repeated
or scaled, and the result is marked as an estimate.

## Designs

```{spec} Shared material library
:id: DES-MAT-001
:status: approved
:links: REQ-PHY-001, REQ-ENV-002, REQ-OUT-001

Each value has a unit, source, uncertainty, and valid range. Runs keep their own copy.
```

```{spec} Muscle fatigue and heat
:id: DES-MAT-002
:status: approved
:links: REQ-PHY-001, REQ-DEV-001

Three-state fatigue limits activation at every muscle level. Heat enters the body's heat
study.
```

```{spec} Wear and life estimates
:id: DES-MAT-003
:status: approved
:links: REQ-PHY-001

Calculated from stored contact and stress results, and always marked as estimates.
```

Source for fatigue: [Looft et al., 2018](https://pmc.ncbi.nlm.nih.gov/articles/PMC6092960/).
