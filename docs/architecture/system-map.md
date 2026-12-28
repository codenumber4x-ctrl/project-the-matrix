# System map

A clickable map of the whole system, drawn with LikeC4 in the C4 style. Start at the top and
click down: surroundings, programs, modules, and functions. It is drawn from the same source as the
[module pages](../modules/index.md): 103 modules, 477 functions, and 539 calls between them.

| Group in the map | Shows |
|---|---|
| 1 and 2, Start here | The platform, its users and outside tools; our programs, libraries, and files |
| Everything on one page | All programs, modules, and tools, without arrows |
| 3 Inside each program | Modules of one program, and what they use |
| 4 Functions and what they call | For each module: its functions, who calls them, and what they call |
| 5 Outside tools | Each tool, its version, licence, and which part of ours uses it |
| 6 Where it runs | One computer, Windows, or a cluster |
| 7 Flows | Fourteen flows, played one step at a time |

## Open it

Install [Node.js](https://nodejs.org/) 22.24 or later. The steps, and what to do when something
fails, are in the README of the repository. In the repository folder:

```bash
npx likec4@1.62.0 start docs/architecture/map
```

To get one file that opens in any browser:

```bash
npx likec4@1.62.0 build --output-single-file --use-hash-history -o map-site docs/architecture/map
```

Then open `map-site/index.html`. This browser page is only for reading the plan. The platform
itself is a desktop program.

## Read it

- **Click the magnifier** on a box to go one level deeper. Click a box for its details.
- **Click a function** for its inputs, output, and errors.
- **Ctrl+K** searches for any part, function, or tool.
- **In a flow, press Start**, then the arrows. Some steps say why they happen.
- Dark blue boxes are programs, purple are libraries, light blue are parts, grey are functions
  or groups, and orange are tools made by others.
- A solid arrow means files or SSH. A dashed arrow means a call.

Function names are proposals until the code exists.

## Change it

| File in `docs/architecture/map/` | Holds |
|---|---|
| `platform.c4` | Our programs, modules, functions, and calls. Written by `docs/modules/build_modules.py` |
| `views-parts.c4` | One picture for each program and module. Written by the same script |
| `system.c4` | The platform, its user, and its files |
| `tools.c4` | Outside tools |
| `views.c4` | The other pictures |
| `flows.c4` | The flows |
| `where-it-runs.c4` | Computers and environments |
| `notation.c4` | Kinds of box, arrow, and colour |

Check after a change:

```bash
npx likec4@1.62.0 validate docs/architecture/map
```
