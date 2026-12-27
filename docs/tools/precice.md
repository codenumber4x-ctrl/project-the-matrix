# preCICE

**Coupling separate solvers.**

| | |
|---|---|
| Planned version | 3.4.0. 3.5.0 is out, but does not yet install with DOLFINx |
| Licence | LGPL-3 |
| Official links | [source](https://github.com/precice/precice), [documentation](https://precice.org/docs.html), [releases](https://github.com/precice/precice/releases) |
| Delivered in | Standard pack |
| First needed in | Stage 8 of the [roadmap](../roadmap.md) |

- **We use it for:** Exchange of force, motion, heat, and flow between solvers.
- **We do not use it for:** Physics joined inside one solver.
- **How it runs:** Library loaded by each adapter.
- **GPU:** Not needed.
- **Known limits:** No FEBio adapter found. conda-forge has Linux and Intel Mac packages only.
- **Alternatives:** Kratos CoSimulation.
