# FEBio

**Tissue mechanics.**

| | |
|---|---|
| Planned version | 4.13 |
| Licence | MIT source. Website downloads cannot be redistributed, so we build from source |
| Official links | [source](https://github.com/febiosoftware/FEBio), [documentation](https://help.febio.org/), [releases](https://github.com/febiosoftware/FEBio/releases) |
| Delivered in | Standard pack |
| First needed in | Stage 5 of the [roadmap](../roadmap.md) |

- **We use it for:** Muscle, tendon, skin, bone, contact, rigid bodies and joints, fluid in tissue, tissue-fluid interaction.
- **We do not use it for:** Room air, sound, very large models.
- **How it runs:** Separate program. `.feb` (XML) in, `.xplt` (binary) out.
- **GPU:** None found.
- **Known limits:** One computer per simulation. Mortar contact is marked experimental. New equations need a C++ plugin.
- **Alternatives:** Kratos, FEniCSx, SOFA.
