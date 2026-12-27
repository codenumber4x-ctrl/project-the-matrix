# Where each part runs

The [system map](system-map.md) shows this as pictures, under "Where it runs".

| Part | Process | Laptop | Windows | Cluster |
|---|---|---|---|---|
| Window | `matrix` | Yes | Inside WSL2 | Usually no. It connects from the laptop |
| Command line, Python | `matrix COMMAND`, `python` | Yes | Inside WSL2 | Yes |
| Geometry and mesh worker | `matrix-geometry` | Yes | Inside WSL2 | Yes, for large meshes |
| Engine | `matrix-engine` | Yes | Inside WSL2 | Yes, one for each job |
| Device runtime | `matrix-devices` | Yes | Inside WSL2 | Yes, beside the engine |
| Compare, fit, report | `matrix-analysis` | Yes | Inside WSL2 | Yes |
| Solvers, renderers | Their own | Yes, one environment each | Inside WSL2 | Yes, in an Apptainer image |
| Project folder | None | Linux disk | Linux disk of WSL2 | Copied for the job |
| Results | None | Project folder | Same | Shared disk first, then copied back |

Core, adapters, results, and the tool manager are libraries. They run inside the programs
above, not on their own.

## How they are connected

| From | To | By | If it breaks |
|---|---|---|---|
| Window | Engine on the same computer | gRPC, local only | The run goes on. The window connects again |
| Laptop | Cluster | SSH, with the user's own set-up | The job goes on. Results are fetched later |
| Engine | Solver | Files and process control | The run stops, and the window stays open |
| Solver | Solver | preCICE | Go back to the last saved point |

No part listens on the open network. No internet is needed after installation. Versions and
packages are in [build and release](../build/build-and-release.md), and cluster details in
[Slurm and GPU support](slurm-and-gpu.md).
