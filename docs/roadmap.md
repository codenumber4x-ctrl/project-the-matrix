# Roadmap

What is built, in what order, and the test that ends each stage. A stage starts only after
the one before it is approved. There are no dates, because the team size is not known.

**Begun early:** on 27 December 2026 the owner approved the plan as a starting point and asked to
begin before all trials are done. Stage 3 has begun beside stage 2. Trial T1 must still be answered
before work on the window starts.

**Whole body first:** inside these stages, work follows the four steps of the [first
deliverable](first-deliverable.md), as in [decision 0020](decisions/0020-whole-body-first.md).

```mermaid
flowchart TD
  S0[0 Requirements] --> S1[1 Design and GUI mockup]
  S1 --> S2[2 Trials]
  S2 --> S3[3 Foundation]
  S3 --> S4[4 Geometry and mesh]
  S4 --> S5[5 First physics: tissue]
  S5 --> S6[6 Body and devices]
  S5 --> S7[7 Environment: air, heat, sound, light]
  S6 --> S8[8 Coupling and cluster]
  S7 --> S8
  S5 -.-> H["Hearing, a test case"] -.-> S8
  S8 --> S9[9 Fitting, plugins, release]
```

| Stage | Order of work inside it | Ends when |
|---|---|---|
| 0 Requirements | Journey, owner's answers, accuracy and size targets | Owner approves |
| 1 Design | These documents, then the full GUI mockup | Owner approves both, and users complete five tasks in the mockup |
| 2 Trials | T1 to T14 below | Each trial has a written answer and any changed decision |
| 3 Foundation | Build system, project files, commands, tool installer, command line, Python, empty window | A project is created in one interface and opened in the others; TST-CORE pass |
| 4 Geometry and mesh | Import, repair, regions, meshes, quality, every part of Z-Anatomy | TST-GEO and TST-MESH pass |
| 5 First physics | Adapter contract, catalogue, FEBio, results view, muscle H2 | TST-ADP, TST-VIS, and the tissue part of TST-MECH pass |
| 6 Body and devices | Chrono, muscle H1, circuits, sensors, controllers, custom PDEs | E2 runs; TST-DEV, TST-NRV, and TST-EQN (custom equations) pass |
| 7 Environment | Air, heat, dust, sound, light, camera, realistic images, starter library | E3, E4, and E5 run; TST-FLOW, TST-SND, TST-LGT, and TST-LIB pass |
| 8 Coupling and cluster | preCICE, internal flow, Slurm, containers, restart, large results, then the World view in a room and a street | E1 and E6 run on a laptop and a cluster; TST-RUN and TST-WLD pass |
| Hearing, a test case beside stages 5 to 8 | First chain, H1 to H5, then true shapes in 3D, H6 to H11, then brain and balance, as in [hearing](components/hearing.md) | First chain: its TST-HEAR tests run, and every known failure is stored. 3D: middle ear and passive cochlea pass theirs |
| 9 Release | Fitting, plugins, large pack, installers, user guides | E7 runs; a new user installs and completes E1 on a clean computer |

Stages 6 and 7 can run at the same time if there are enough people.

## Trials

Small throwaway tests. They answer questions that reading could not.

| Trial | Question | Passes if | If it fails |
|---|---|---|---|
| T1 | Can our own C++ window be built on ParaView 6.2? | Our menu, outline, and a ParaView view work together | Use VTK directly and build more ourselves |
| T2 | Can all FEBio features be listed, with units and defaults? | A complete list is produced | Add missing details from its manual |
| T3 | Can FEBio solve the Z-Anatomy upper arm? | It converges on a laptop, and we know time and memory | Smaller region, simpler contact |
| T4 | Do H1 and H2 muscle agree, in Chrono and FEBio? | Force and length match within a stated limit | Fix the fitting between levels |
| T5 | Can MOOSE solve sliding contact across several computers? | Correct Hertz and sliding results, and it gets faster | Test other tools, or plan our own solver |
| T6 | Can FEBio exchange data through preCICE? | A simple coupled case matches a single-solver answer | Use Kratos or FEBio's own fluid coupling |
| T7 | Do OpenFOAM and FEniCSx agree on heat at a surface? | Heat leaving one enters the other | Use one solver for both |
| T8 | Can wave and ray sound be joined, and is a ray tool accurate enough? | The joined result matches a small full-wave case | Write our own ray method, or limit the frequency range and say so |
| T9 | Is 3D fast enough on WSL2? | A 10 million triangle model turns smoothly | Advise Linux, or bring native Windows forward |
| T10 | Can the tools be installed side by side, and does MPI match a real cluster? | All start on a clean computer and one cluster | Separate containers per tool |
| T11 | Can an OpenUSD scene with skin, glass, and smoke be converted for Mitsuba 3? | Images match a hand-made scene | Test Cycles, which can be driven from OpenUSD |
| T12 | Can body, eye, and ear step together in a small street? | Reaction delays are right, and the time per step is known | Fewer pictures, sound worked out beforehand, or a cluster only |
| T13 | Does a rebuilt room corner match its photograph? | The [realism limits](components/light-and-rendering.md) are met | Find whether shape, material, or light is at fault, then improve that |
| T14 | Can fluid on both sides of a thin membrane be solved one frequency at a time, on a real cochlea? | FEniCSx and a second tool agree within 1 dB on one slice at 1 kHz, and time and memory for a whole cochlea are known | Test Code_Aster and Elmer, or leave out viscosity and say so |

**Early answers:** T1 passed on 27 December 2026: our own C++ window showed our menu and outline, a
ParaView view with a solved thigh bone, all ParaView filters, and its Python shell. T2 is answered with limits: all 1,429
FEBio features and 3,011 settings are [listed](inventories/febio-materials.md), 653 carry units,
and 182 have no real default, so our adapter must always write them.

T1, T3, and T5 come first among the trials, because a failure there changes the plan most.

## Main risks

| Risk | Effect | Response |
|---|---|---|
| Eye pictures are slow | A second of World view takes minutes or hours | Small eye pictures, graphics card, estimate before running |
| Very wide scope | Nothing finishes | Stages with a test at each end |
| Detailed contact at whole-body size | No existing tool does it | T5, then decide with evidence |
| Coupled solvers become unstable | Wrong or failed runs | Combined solve where the link is strong |
| Z-Anatomy surfaces overlap or have gaps | Long manual repair | Take all parts through one path, one by one, and list those that fail |
| The whole body in full detail is too large for a laptop | It cannot be solved at once there | One by one, or simplified with one region in detail. A cluster for the rest |
| Hearing: the published models fail some human measurements | Users trust a wrong value | Failures are shown beside each result. No extra fitting |
| Hearing: shapes come from different people, some not for sale | Joins with gaps, or shapes that must be removed | CC BY 4.0 sources first, kept apart, with the gap stated |
| Missing material data | Precise-looking but wrong results | Source and uncertainty stored with every value |
| A tool changes licence or stops | Part of the platform is lost | Adapters, and fixed versions |
| Two versions of one library | Crashes | Each tool in its own environment |

## Status

See [status](STATUS.md).
