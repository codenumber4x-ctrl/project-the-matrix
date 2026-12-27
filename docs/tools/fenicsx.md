# FEniCSx (DOLFINx)

**User-written PDEs and heat.**

| | |
|---|---|
| Planned version | 0.11 |
| Licence | LGPL-3 |
| Official links | [source](https://github.com/FEniCS/dolfinx), [documentation](https://docs.fenicsproject.org/) |
| Delivered in | Standard pack |
| First needed in | Stage 6 of the [roadmap](../roadmap.md) |

- **We use it for:** Custom PDEs, heat, electrical fields in sensors.
- **We do not use it for:** Complex contact.
- **How it runs:** Python program, MPI.
- **GPU:** Linear solves through PETSc. User equations do not move to the GPU by themselves.
- **Known limits:** Contact between bodies needs much extra work.
- **Alternatives:** MFEM, NGSolve, Firedrake.
