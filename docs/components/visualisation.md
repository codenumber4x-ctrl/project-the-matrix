# Results and post-processing

## What ParaView provides and what we add

| ParaView | We add |
|---|---|
| File readers and all filters | Results named by robot part and study |
| Slices, contours, streamlines, volume views | Contact maps over skin, muscle and joint views |
| Plots and animation | Device signals beside the 3D view, in step |
| Python scripting | Comparison between runs and with experiments |
| Server for large results | Connection through SSH, set up by the platform |
| Catalyst, for viewing during a run | Live progress in the Jobs panel |

Every ParaView filter stays reachable. Our own tools are shortcuts, not replacements.

## Checks shown with results

Balance of force, energy, mass, and heat; how well each step converged; and the mesh
refinement result if there is one. A picture without these can look more certain than it
is, so exports include the study's status.

## Designs

```{spec} Results view on ParaView
:id: DES-VIS-001
:status: proposed
:links: REQ-VIEW-001

Small results load on the desktop. Large ones stay on the cluster, and a ParaView server
sends images. The user sees the same tools either way.
```

```{spec} Compare runs
:id: DES-VIS-002
:status: proposed
:links: REQ-FIT-001

Show changed settings as a list, and results side by side, as a difference, or as plots.
```

```{spec} Open exports
:id: DES-VIS-003
:status: proposed
:links: REQ-OUT-003

Data as VTKHDF and CSV, images as OpenEXR and PNG, sound as WAV, and reports as PDF.
```
