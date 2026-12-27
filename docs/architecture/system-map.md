# System map

A clickable map of the whole system, drawn with LikeC4 in the C4 style. Start at the top and
click down: surroundings, programs, parts, and functions.

| Group in the map | Shows |
|---|---|
| 1 and 2, Start here | The platform, its users and outside tools; our programs, libraries, and files |
| Everything on one page | All programs, parts, and tools together |
| 3 Inside each program | Parts of one program, and what they use |
| 4 Functions | The low-level functions and commands of each part |
| 5 Outside tools | Each tool, its version, licence, and which part of ours uses it |
| 6 Where it runs | One computer, Windows, or a cluster |
| 7 Flows | Ten flows, played one step at a time |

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
- **Ctrl+K** searches for any part, function, or tool.
- **In a flow, press Start**, then the arrows. Some steps say why they happen.
- Dark blue boxes are programs, purple are libraries, light blue are parts, grey are functions
  or groups, and orange are tools made by others.
- A solid arrow means files or SSH. A dashed arrow means a call.

Function names are proposals until the code exists.

## Change it

| File in `docs/architecture/map/` | Holds |
|---|---|
| `platform.c4` | Our programs, parts, and functions |
| `tools.c4` | Outside tools, and who uses what |
| `views.c4` | The pictures |
| `flows.c4` | The flows |
| `where-it-runs.c4` | Computers and environments |
| `notation.c4` | Kinds of box, arrow, and colour |

Check after a change:

```bash
npx likec4@1.62.0 validate docs/architecture/map
```
