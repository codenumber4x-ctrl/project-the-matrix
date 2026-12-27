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

## Lessons for later work

- Each reply had been redesigning the platform around the latest message. The coverage
  list in `PLAN.md` exists to stop that.
- A general claim about a tool does not cover each of its parts. Kratos runs on many
  machines, but its contact module does not. Check the part we need.
