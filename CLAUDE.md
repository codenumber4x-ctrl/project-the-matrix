# Project The Matrix

## What this project is

An open-source desktop platform for simulating any robot in any environment: geometry,
meshing, flexible multibody FEA, fluids, heat, sound, light, sensors, actuators, and
custom PDEs and ODEs. It has a GUI, CLI, and Python interface, and runs on a laptop or a
cluster. It is offline simulation, not real time, and does not use MuJoCo-style models.

Clone's robot is the first use case, not the limit. Keep every design general.

**Current focus:** a human-like body with human-like muscles only. Leave out motors,
batteries, hydraulic drives, and ROS until the project owner brings them back.

## Current stage: foundation, code has begun

- The project owner approved the plan as a starting point on 27 December 2026. Code follows it.
- Suggest a change to the plan as a `proposed` decision, and wait for the owner. Small libraries
  nobody had seen are the only exception.
- Never change the source code of a dependency. Ask the owner first.
- Make no 3D models of our own, also not for tests. Use Z-Anatomy or BodyParts3D.
- Check proposals against the coverage list in `docs/PLAN.md`. Do not drop or narrow an
  item without asking.
- The GUI is a native desktop application, not a browser application.

## Where to look

Read only what the task needs.

- Scope, folder layout, or where a subject is planned: `docs/PLAN.md`
- What is done and what is next: `docs/STATUS.md`. Update it with every change
- What the software must do, and the first deliverable: `docs/first-deliverable.md`
- Order of work, trials, risks: `docs/roadmap.md`
- How parts fit, flows, files, jobs: `docs/architecture/`. Clickable map: `docs/architecture/map/`,
  update it when a part, tool, or function changes. Overview by topic: `arc42.md`
- Any module, function, command, data record, or error: `docs/modules/`. Edit only
  `docs/modules/source/`, then run `build_modules.py`. It also writes the map's `platform.c4`
- Loading, exporting, or working on one file: `docs/components/importing.md`. Using every function of a tool:
  `docs/components/tool-control.md`. Names to use: `docs/interfaces/naming.md`
- Tests and test tools: `docs/testing/test-plan.md`. Each planned test, with its limit:
  `docs/testing/cases/`
- Building, testing, and getting the tools: `README.md`, with commands in `pixi.toml`
- Versions, packaging, containers, licences: `docs/build/build-and-release.md`
- What the platform must do: `docs/requirements/`, starting with `user-journey.md`
- Writing or building documents: `docs/planning-tools.md`
- C++ version, compiler, build scripts: `docs/build/language-and-compatibility.md`
- Before running or installing a tool: its page in `docs/tool-checks/`
- Full FEBio and ParaView feature lists: search `docs/inventories/`, do not read whole
- Any new software, even for documents: add it to `docs/tools/software-register.md`
- An external tool: its page in `docs/tools/`. All links and versions:
  `docs/tools/links-and-releases.md`
- A part we build: its page in `docs/components/`
- GUI, CLI, Python, or configuration: `docs/interfaces/`, with mockups in `design/gui/`
- Before joining a finished part, or choosing a tool, language, or format: the skill `check-plan`, which
  finds where the code has left the plan. `tests/check_plan.py` is its automatic half
- Why something was chosen: `docs/decisions/`, and how it changed: `docs/history.md`

## Who this is for

Our primary customer is Clone Robotics, which develops humanoid robots with a
human-like skeleton driven by artificial muscles. This is the kind of robot we are
developing for: a flexible, muscle-driven body, not rigid links with ideal joint motors.
Our engineers will use the platform to support that research.

## Why we use human muscle models

The first actuator system in the platform is modelled on human skeletal muscle.

- **Close match:** the target actuators are human-like muscles, so human muscle is a
  close stand-in for them.
- **Well tested:** human muscle models are established and have been tested extensively.
- **Many benchmarks:** human muscle is widely studied, so there is a large body of
  published data to validate our solvers against.
- **No proprietary details needed:** we can develop and validate using only published
  models and data.

The platform itself stays robot- and actuator-agnostic. Other actuators come later.

## Stand-in body: Z-Anatomy

We use [Z-Anatomy](https://github.com/Z-Anatomy/Models-of-human-anatomy), an open 3D
atlas of human anatomy, in place of a Clone robot. Its bones, muscles, and skin are our
reference body.

- **Why:** proprietary Clone details must not be shared with an LLM, so all planning and
  development here uses this public model instead.
- **Licence:** CC BY-SA 4.0, so attribution is required and adapted models must be shared
  under the same terms. Keep the models and anything derived from them separate from the
  platform's code.
- **Exceptions:** the kidney model is non-commercial. Do not use it. The inner-ear model is
  non-commercial too, but the owner allows it. Keep it private and apart from the rest, as in
  `docs/decisions/0026-inner-ear-as-a-test-case.md`.

## Confidentiality

Naming Clone Robotics and saying "human-like muscles" is fine. Never record details of
their proprietary work here: no unpublished designs, equations, parameters, or
measurements. Do not ask for them either. Use published human muscle models and data.
