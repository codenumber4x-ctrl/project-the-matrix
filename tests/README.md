# Tests

No test code exists yet. This folder shows where it will go. What each test does, its answer,
and its limit are in [the planned tests](../docs/testing/cases/index.md).

| Folder | Holds | Planned tests |
|---|---|---|
| `unit/` | One function or rule | Kind: unit |
| `tools/` | Each outside tool, and its known troubles | Kind: contract |
| `verification/` | Known answers, and agreement between solvers | Kinds: verification, cross-check |
| `integration/` | Several parts together, joined solvers, security | Kinds: integration, coupling, security |
| `failure/` | What happens when something breaks | Kind: failure |
| `gui/` | Pages, states, keyboard, sizes | Kind: GUI |
| `validation/` | Comparison with measurements | Kind: validation |
| `performance/` | Speed and memory | Kind: performance |
| `end-to-end/` | Whole studies | Kind: end to end |
| `data/` | Small inputs, with source and licence | |

Rules:

- A test file carries the ID of its planned test, for example `TST-MUS-104`.
- A test is written before the part that it checks.
- A limit changes only as [decision 0017](../docs/decisions/0017-tests-first.md) allows.
- Anatomy shapes are CC BY-SA 4.0. They are downloaded when needed and never stored here.
