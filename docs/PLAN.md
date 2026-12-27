# The Matrix: initial plan

Status: **planning**. Everything here is a draft until approved. No product code yet.

## What it is

An open-source desktop platform for simulating any robot in any environment: import or
build a model, mesh it, set up the physics, solve, and explore the results. It has a GUI,
a command line, and a Python interface, and runs on a laptop or a cluster. It is offline
simulation, not real time.

## Coverage list

Nothing leaves this list without the project owner's decision.

1. Any robot, any actuator, any environment
2. CAD, scans, repair, meshing, mesh quality
3. Flexible multibody FEA, soft tissue, contact, impact (no MuJoCo-style models)
4. Internal and external flow, heat, particles
5. Sound, light, cameras
6. Sensors, circuits, controllers, actuators
7. Custom PDEs and ODEs, and fitting their parameters to data
8. Physics solved alone, in sequence, or coupled
9. Simple to advanced models
10. Post-processing, photorealistic rendering, audio
11. Desktop GUI, CLI, Python, configuration files
12. Laptop, cluster, Slurm, GPU, resource checks
13. Plugins, bundling, licences, builds, containers
14. Testing, CI/CD, traceability, documentation
15. Case studies and references

## Main parts

| Part | Job |
|---|---|
| Desktop app | Native GUI, proposed on top of ParaView and Qt |
| CLI and Python | The same functions without the GUI |
| Core | Project data, commands, units, validation |
| Engine | Studies, jobs, coupling, preflight checks |
| Adapters | Connect each external tool and expose all its features |
| Devices | Sensors, actuators, circuits |
| Plugins | Extensions, including private ones |

We build these parts. Solvers, meshers, and renderers are existing tools, installed as
separate packages. Which tools we use is recorded in `docs/tools/` once decided.

## Folder architecture

Empty folders hold a `.gitkeep` file until they have content.

```text
CLAUDE.md             context for Claude
docs/
  PLAN.md             this file
  planning-tools.md   how to install and use the planning tools
  index.md, conf.py   contents page and settings for the built manual
  requirements/       what the platform must do
  architecture/       how it fits together, flow charts
  decisions/          one file per decision, with the reason
  components/         design of each part we build
  tools/              one page per external tool, with links
  interfaces/         GUI, CLI, Python, configuration
  case-studies/       ANSYS, Blender, DaVinci Resolve, Unreal, and others
  testing/            test plans
  build/              Linux, WSL2, containers, releases
  references/         papers, datasets, standards
design/gui/           GUI mockups
apps/desktop/         desktop application
apps/cli/             command line
core/                 project data, commands, units
engine/               studies, jobs, coupling
adapters/             one folder per external tool
devices/              sensors, actuators, circuits
python/               Python interface
plugins/              example plugins
packaging/            installers and containers
tests/                unit, tools, integration, end-to-end
examples/             sample projects
```

## Stages

1. **Plan:** requirements, case studies, architecture, tool pages, test plan
2. **GUI mockup:** every screen, menu, and state, approved before GUI code
3. **Trials:** small throwaway tests of the riskiest choices
4. **Build:** one part at a time, each with its tests
5. **Release:** Linux and WSL2 first

A stage starts only when the project owner approves the one before it.
