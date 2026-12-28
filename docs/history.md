# How the design developed

A record of what was proposed, what the project owner said, and what is current. The
reason for each choice is in `decisions/`.

| # | Subject | First proposal | What changed it | Current position |
|---|---|---|---|---|
| 1 | Purpose | World generator for training robots, on an existing robot solver | Owner: a central platform, as Blender, Unreal, ANSYS, and VS Code are for their fields | General multiphysics platform for robots |
| 2 | Timing | Not discussed | Owner: largely offline | Offline; the controller runs in simulated time |
| 3 | Mechanics | Newton, MuJoCo, Chrono | Owner: no MuJoCo; flexible multibody FEA as in ANSYS | MuJoCo and Newton removed (Newton relies on MuJoCo Warp) |
| 4 | Physics use | Coupled runs | Owner: must also solve one physics at a time | Alone, in sequence, or coupled |
| 5 | Sound | Unclear if it meant self-location | Owner: compute the sound that reaches the robot | Sound computed at each sensor |
| 6 | Sensors, actuators | Simple devices | Owner: custom PDE and ODE models, spread over the body | Devices are full physics models |
| 7 | Data | Not discussed | Owner: use data to find PDE parameters | Parameter fitting with uncertainty |
| 8 | Muscle | Braided-tube (McKibben) model | Owner: the target actuator mirrors human muscle | Human muscle models |
| 9 | Reference body | Unnamed humanoid | Owner: use Z-Anatomy | Z-Anatomy, public data only |
| 10 | Tissue solver | Kratos, with FEBio as a check | Owner suggested FEBio; it has muscle and tissue models built in | FEBio leads |
| 11 | Cluster mechanics | Kratos | Its documentation says contact has no MPI support | Open: MOOSE is the first candidate, to be tested |
| 12 | GUI | Qt desktop, then browser | Owner: no browser | Native desktop |
| 13 | 3D view | Plain VTK | Owner: why not ParaView | Build on ParaView |
| 14 | GUI language | Python (PySide6) | Building on ParaView needs C++ | C++ window, Python for scripts and simple panels |
| 15 | Tool features | Selected features | Owner: include all materials and PDEs of each tool | Every feature, read automatically |
| 16 | Delivery | Three installers | Owner asked whether tools are bundled or installed by command | Both: a core, plus tools added by command |
| 17 | OpenFOAM version | 2412, the conda-forge version | v2612 is the current release | v2612, packaged by us |
| 18 | First body | Any robot, with motors, batteries, and ROS 2 in the designs | Owner: human-like body and muscles only for now, to compare with human data | Other actuators and ROS moved to a later list |
| 19 | Qt version | 6.8, from the VFX Reference Platform | ParaView 6.2 needs Qt 6.9 or newer | 6.12.1, tested together with ParaView |
| 20 | GUI mockup tool | A small Qt program with sample data | Owner: a mockup without coding it | Qt Widgets Designer files, which the real program can load |
| 21 | First delivery | Elbow lifting a load | It needs four tools at once | One human muscle, compared with published data |
| 22 | OpenFOAM version | v2612 | Its files were not available when checked | v2606 |
| 23 | Touch and nerves | Touch skin as a circuit only | Owner: use TouchSim, with nerve input, output, and computation | A nerve loop from public models, with a replaceable rule |
| 24 | Tests | Groups, with details left for later | Owner: agree on tests before anything else | 183 single tests, with the first 63 agreed before code |
| 25 | Mockup content | One normal state of ten windows | Owner: show everything, including errors, solvers, files, and help | 54 page views and 115 windows |
| 26 | Command line | About 15 commands | Owner: cover it as ANSYS does. ANSYS records and runs scripts without a window | Recorded scripts first, with a command for each common task as well |
| 27 | Mockup result pictures | Drawn, mostly as flat slices | Owner: they looked 2D | Small real 3D runs. Every other picture is marked as a sample |
| 28 | World view | Scenes, eyes, ears, and nerves planned apart | Owner: step the robot through a near real place | One loop and one page that join them, for rooms and streets |
| 29 | Realistic scenes | Users bring their own, and realism is judged by eye | Owner: near real scenes are needed | A starter library with physical values, and a measured comparison with photographs |
| 30 | First tests and muscle | 68 tests proposed, muscle not chosen | Owner approved the tests. One muscle has direct human measurements | Tests fixed. Gracilis proposed, with its data and weak spots |
| 31 | Whole map, imports, tool control | A map of 40 boxes. Import looked like STEP only. All features promised for solvers | Owner: see the whole system, load whole environments, control every tool, use familiar names | A map down to functions, scene formats and their gaps, one list of functions for every tool, established names, arc42 pages |
| 32 | Code design and no lock-in | A map with 116 loose functions, and work that seemed to flow only forward | Owner: the plan must be as complete as the code, and one step alone must be possible | One source for 387 functions and their calls, shown in the manual, map, and mockup; single-file work; exports at every step |
| 33 | Menus compared | Five short menus, no Save, nine settings pages | Owner: check ANSYS, Blender, Unreal, and others for what we missed | 31 items and seven settings pages added, each tied to a window, function, requirement, and test. The checker now also compares the older pages |
| 34 | Plan approval | Code only after every trial and every open decision | Owner: start implementing the plan | Approved as a starting point on 27 December 2026. Decisions 0006, 0008 to 0012, 0015, and 0018 accepted. Trials go on beside the first code, and T1 comes before the window |
| 35 | Where to start | One muscle, the gracilis | Owner: the whole system, starting with Z-Anatomy, its shapes or their original, and no 3D shapes of our own | [Whole body first](decisions/0020-whole-body-first.md), in four steps. Gracilis rejected, its data kept as a reference. Which muscle's data judges the model is open |
| 36 | Shapes for tests | Z-Anatomy, read through Blender | Its files do not state their own size. The scans it came from do | [BodyParts3D for tests](decisions/0021-bodyparts3d-for-tests.md), accepted. Z-Anatomy stays the reference body |
| 37 | Dependencies | Behind adapters, with nothing said about changing them | Owner: do not change their code, and ask first. Everything modular and pluggable | [Used as they are](decisions/0022-dependencies-unchanged.md). Only build settings differ |
| 38 | Language of the FEBio adapter and program runner | Python files | Owner: C++ is the program, Python is for scripting | [C++ files](decisions/0023-adapter-files-in-cpp.md), accepted. Text logs first, `.xplt` later |
| 39 | Settings format | TOML on the page about languages, YAML everywhere else | Decision 0012 says YAML and is now accepted | YAML. The page is corrected |
| 40 | Tests with an exact answer | A block, a beam, a membrane, a ball, and a straight muscle | Owner: use real bones and muscles for these too | Six tests reworded, every limit unchanged. Later tests follow before their deliverable |
| 41 | First version, reviewed | Study files and checks in C++; a shape with holes only gave a warning | Owner: yes to all three suggestions | Python for now, [moved to C++ with projects](decisions/0024-checks-in-python-first.md). [Holes stop a run](decisions/0025-holes-stop-a-run.md) unless allowed |
| 42 | Laptop, first computer, imports | Open questions | Owner answered | Windows with WSL2 first. Up to 200,000 elements on a laptop. STEP, meshes, and scenes each come with a test |
| 43 | Measurements that judge the muscle model | Open since the gracilis was refused as first muscle | Owner: as test data only | [Gracilis data](references/muscle-data.md) judges the model. The work stays the whole body |
| 44 | Base of the window | Trial T1 pending | The trial passed | [ParaView](decisions/0006-paraview-foundation.md) confirmed |
| 45 | Hearing | The inner ear was left out, and hearing ended at a microphone | Owner: a full test case of human hearing | [Hearing](components/hearing.md): five links that can be built now, 3D links on true shapes later. [Tools proposed](decisions/0027-solving-hearing.md) |

## Lessons for later work

- Each reply had been redesigning the platform around the latest message. The coverage
  list in `PLAN.md` exists to stop that.
- A general claim about a tool does not cover each of its parts. Kratos runs on many
  machines, but its contact module does not. Check the part we need.
