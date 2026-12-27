# Apptainer

**Containers on clusters.**

| | |
|---|---|
| Planned version | 1.6.1 |
| Licence | BSD-3 |
| Official links | [source](https://github.com/apptainer/apptainer), [documentation](https://apptainer.org/docs/), [releases](https://github.com/apptainer/apptainer/releases) |
| Delivered in | On clusters |
| First needed in | Stage 8 of the [roadmap](../roadmap.md) |

- **We use it for:** Running the engine without administrator rights.
- **We do not use it for:** The desktop application.
- **How it runs:** Separate program.
- **GPU:** NVIDIA and AMD options.
- **Known limits:** The container's MPI must match the cluster's.
- **Alternatives:** Podman or Docker, for building images.
