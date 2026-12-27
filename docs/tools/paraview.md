# ParaView and VTK

**Results and 3D view.**

| | |
|---|---|
| Planned version | 6.2.1 (VTK 9.7) |
| Licence | BSD-3 |
| Official links | [source](https://github.com/Kitware/ParaView), [documentation](https://docs.paraview.org/), [releases](https://github.com/Kitware/ParaView/tags) |
| Delivered in | Core |
| First needed in | Stage 3 of the [roadmap](../roadmap.md) |

- **We use it for:** Readers, filters, plots, animation, remote rendering, scripting, viewing a running study.
- **We do not use it for:** Projects, meshing, physics set-up.
- **How it runs:** Libraries inside our window, plus a server on clusters.
- **GPU:** Optional.
- **Known limits:** Its server has no login, so it is reached only through SSH.
- **Alternatives:** Plain VTK.
