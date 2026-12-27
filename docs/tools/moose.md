# MOOSE

**Candidate for contact on clusters.**

| | |
|---|---|
| Planned version | Dated versions, newest 2026-09-25. Fixed in T5 |
| Licence | LGPL-2.1 |
| Official links | [source](https://github.com/idaholab/moose), [documentation](https://mooseframework.inl.gov/), [releases](https://github.com/idaholab/moose/tags) |
| Delivered in | Large pack |
| First needed in | Stage 2 of the [roadmap](../roadmap.md) |

- **We use it for:** Large bodies with contact on many computers, if T5 passes.
- **We do not use it for:** Everyday tissue work.
- **How it runs:** Separate program with text input.
- **GPU:** Kokkos work in progress.
- **Known limits:** Its contact module covers frictionless, frictional, and glued contact, with node-face or mortar methods. We found no statement that contact works across several computers, so T5 tests it.
- **Alternatives:** Our own solver on PETSc.
