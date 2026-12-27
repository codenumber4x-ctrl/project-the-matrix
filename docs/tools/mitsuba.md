# Mitsuba 3

**Light and realistic images.**

| | |
|---|---|
| Planned version | 3.10.0 |
| Licence | BSD-3 |
| Official links | [source](https://github.com/mitsuba-renderer/mitsuba3), [documentation](https://mitsuba.readthedocs.io/), [releases](https://github.com/mitsuba-renderer/mitsuba3/releases) |
| Delivered in | Standard pack |
| First needed in | Stage 7 of the [roadmap](../roadmap.md) |

- **We use it for:** Realistic images, spectral light, light reaching a camera.
- **We do not use it for:** Editing scenes by hand.
- **How it runs:** Python library in its own process.
- **GPU:** NVIDIA, or CPU.
- **Known limits:** Ray tracing alone omits diffraction. Its documentation lists no OpenUSD reader, so we write a converter.
- **Alternatives:** Cycles, PBRT, ParaView's ray tracing.
