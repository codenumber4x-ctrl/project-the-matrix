# Light, cameras, and realistic images

Two different jobs use the same scene:

1. **Images for people:** realistic pictures and film of the robot and its surroundings.
2. **Images for the robot:** what its own camera would record.

## Realism

It comes from the scene as much as the renderer: measured materials, real light sources,
detailed surfaces, and correct exposure. The scene is stored in OpenUSD. Deformed bodies,
dust, and fluid surfaces come from the simulation, so an image shows the computed result.

| Need | Tool |
|---|---|
| Fast view while working | ParaView |
| Better quick images | ParaView's ray tracing |
| Final images, and light at a camera | Mitsuba 3 |

**Outputs:** colour, depth, surface direction, part labels, motion, and light by
wavelength.

## The robot's camera

```mermaid
flowchart LR
  A[Scene light] --> B[Housing and window]
  B --> C[Lens: shape, glass, coating]
  C --> D[Light on the image chip]
  D --> E[Photons to electrons]
  E --> F[Noise, amplifier, digitiser]
  F --> G[Image to controller]
```

Users can change the lens, housing, opening, coating, and chip, and compare the images.
Rays do not include diffraction, which matters for small openings, so it is added as a
separate blur.

## Designs

```{spec} One scene for work and final images
:id: DES-LGT-001
:status: proposed
:links: REQ-VIEW-004, REQ-PHY-001

The renderer reads the same scene and results as the 3D view. Nothing is rebuilt by hand.
```

```{spec} Camera as a chain of models
:id: DES-LGT-002
:status: proposed
:links: REQ-VIEW-003, REQ-DEV-003

Lens, chip, and electronics are separate models. The lens comes from Optiland, or from the
user, and is applied to light computed by Mitsuba 3.
```

```{spec} Environments are physical scenes
:id: DES-ENV-001
:status: proposed
:links: REQ-ENV-001, REQ-ENV-002

Each surface refers to one material that holds its mechanical, thermal, optical, and
acoustic properties. A study lists the ones it needs that are missing.
```
