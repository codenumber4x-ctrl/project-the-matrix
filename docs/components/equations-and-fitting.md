# Custom equations and parameter fitting

![Own equation window of the mockup](../../design/gui/screens/window-equation-dark.webp)

*Own equation window in the mockup, with sample data.*

## Writing an equation

PDEs are written in Python in the form FEniCSx uses. This is heat flow:

```python
rho*cp*dt(T)*v*dx + k*dot(grad(T), grad(v))*dx - q*v*dx
```

ODEs are written as functions:

```python
def activation(t, a, u, tau):
    return (u - a) / tau
```

The platform checks units, missing conditions, and unknown names. It cannot promise that
any equation has a sensible answer, so it also offers a test with a known solution.

A new material for FEBio needs a C++ plugin. Creating one from an equation is a later goal.

## Fitting to data

```mermaid
flowchart LR
  A[Load measurements] --> B[Match to place, time, units]
  B --> C[Choose unknowns and limits]
  C --> D{Can the data determine them?}
  D -- no --> E[Say which, suggest an experiment]
  D -- yes --> F[Fit]
  F --> G[Uncertainty]
  G --> H[Test on unused data]
```

When a run is slow, a simplified model stands in for most of the runs, and the final
answer is checked with the full model.

## Designs

```{spec} Equations checked before solving
:id: DES-EQN-001
:status: approved
:links: REQ-PHY-004

Custom equations use the same regions, conditions, and results as built-in physics, and
can be coupled to them.
```

```{spec} Fitting with uncertainty
:id: DES-FIT-001
:status: approved
:links: REQ-FIT-002, REQ-FIT-003

Report a range for every parameter, not one number. Keep part of the data for testing.
Warn when different values fit equally well.
```
