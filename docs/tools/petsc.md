# PETSc

**Large systems of equations.**

| | |
|---|---|
| Planned version | 3.25.6. 3.26.2 is out, but does not yet install with DOLFINx |
| Licence | BSD-2 |
| Official links | [source](https://gitlab.com/petsc/petsc), [documentation](https://petsc.org/release/), [releases](https://petsc.org/release/changes/) |
| Delivered in | Standard pack |
| First needed in | Stage 6 of the [roadmap](../roadmap.md) |

- **We use it for:** Solver engine under FEniCSx and our own solvers.
- **We do not use it for:** Direct use by most users.
- **How it runs:** Library, MPI.
- **GPU:** NVIDIA, AMD, and Intel, partly.
- **Known limits:** GPU support varies by operation.
- **Alternatives:** Trilinos.
