# TouchSim

**Touch nerves of the hand.**

| | |
|---|---|
| Planned version | 0.1.2, commit `c67860f6334728d088b1a5a8de91c058c10368eb` |
| Licence | MIT |
| Official links | [source](https://github.com/hsaal/touchsim), [paper](https://doi.org/10.1073/pnas.1704856114) |
| Delivered in | Standard pack |
| First needed in | Stage 6 of the [roadmap](../roadmap.md) |

- **We use it for:** Turning skin stress into the spikes of touch nerves, in
  [nerves](../components/nerves.md).
- **We do not use it for:** Sliding, hairy skin, or the shape of the skin, which FEBio computes.
- **How it runs:** Python library in its own process.
- **GPU:** None.
- **Known limits:** Flat, elastic skin. No sliding force, fingerprints, or SA2 fibres. Fitted
  to 17 fibres recorded in macaque monkeys. The project has no release tags, so we fix a commit.
- **Alternatives:** Our own nerve model written from published equations.
- **Checked:** [works](../tool-checks/touchsim.md).
