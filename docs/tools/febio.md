# FEBio

**Tissue mechanics.**

| | |
|---|---|
| Version in use | 4.13, commit `32ae206ff`, built unchanged with `pixi run -e tools febio` |
| Licence | MIT source. Website downloads cannot be redistributed, so we build from source |
| Official links | [source](https://github.com/febiosoftware/FEBio), [documentation](https://help.febio.org/), [releases](https://github.com/febiosoftware/FEBio/releases) |
| Delivered in | Standard pack |
| First needed in | Stage 5 of the [roadmap](../roadmap.md) |

- **We use it for:** Muscle, tendon, skin, bone, contact, rigid bodies and joints, fluid in tissue, tissue-fluid interaction.
- **We do not use it for:** Room air, sound, very large models.
- **How it runs:** Separate program. `.feb` (XML) in, `.xplt` (binary) out.
- **Equation solver:** Intel MKL, which is fast but not open source. FEBio also works without it, more slowly.
- **GPU:** None found.
- **Known limits:** One computer per simulation. Mortar contact is marked experimental. New equations need a C++ plugin.
- **Alternatives:** Kratos, FEniCSx, SOFA.
