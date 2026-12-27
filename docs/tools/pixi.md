# Pixi

**Developer and tool environments.**

| | |
|---|---|
| Planned version | 0.87.0 |
| Licence | BSD-3 |
| Official links | [source](https://github.com/prefix-dev/pixi), [documentation](https://pixi.prefix.dev/), [releases](https://github.com/prefix-dev/pixi/releases) |
| Delivered in | Used by the installer |
| First needed in | Stage 3 of the [roadmap](../roadmap.md) |

- **We use it for:** Locked versions for building, testing, and installing tools.
- **We do not use it for:** Clusters without internet.
- **How it runs:** Separate program.
- **GPU:** Not needed.
- **Known limits:** FEBio and Kratos are not on conda-forge, so we package them.
- **Alternatives:** conda-lock, Spack.
