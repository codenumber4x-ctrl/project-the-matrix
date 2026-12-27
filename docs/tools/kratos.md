# Kratos Multiphysics

**Structures and fluid-structure interaction.**

| | |
|---|---|
| Planned version | 10.4.4 |
| Licence | BSD-4 core. Each application has its own licence file |
| Official links | [source](https://github.com/KratosMultiphysics/Kratos), [documentation](https://kratosmultiphysics.github.io/Kratos/), [releases](https://github.com/KratosMultiphysics/Kratos/releases) |
| Delivered in | Large pack |
| First needed in | Stage 8 of the [roadmap](../roadmap.md) |

- **We use it for:** Large structures, fluid-structure studies, a second answer to check FEBio.
- **We do not use it for:** Contact across several computers.
- **How it runs:** Python program with JSON settings.
- **GPU:** Experimental, for coupling mathematics only.
- **Known limits:** Its contact documentation says OpenMP only, no MPI. Contact has been in maintenance mode since 2022. Only Coulomb friction is connected.
- **Alternatives:** MOOSE, FEBio.
