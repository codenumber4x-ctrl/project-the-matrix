# Mockup map

Where each requirement can be seen in the [mockup](gui.md). A screen shows how a requirement
will look. It does not prove that it works, which is the job of the [tests](../testing/cases/index.md).

## Requirements

| Requirement | Shown in |
|---|---|
| REQ-START-001 Same project from every interface | Windows: History, project.yaml, Command line |
| REQ-START-002 Projects never open half-broken | Build page: Blender not installed. Physics page: FEBio not installed. Windows: Start screen, While starting, First start, Open project, Two tools do not fit together, Mitsuba cannot start its fast mode, Tool manager, System check |
| REQ-START-003 Work is not lost | Windows: Start screen, Unsaved work found, History, Files and saving |
| REQ-START-004 Everyone can operate it | Windows: Appearance, Keyboard, Accessibility, Quick keys |
| REQ-START-005 Familiar names | Every page. The list is in [names](naming.md) |
| REQ-START-006 Settings are easy to find and undo | All settings windows. Windows: Project settings, What's new |
| REQ-START-007 Long work and faults can be followed | Windows: Notifications, Network, Logs, Find a faulty plugin, No connection for the download |
| REQ-EDIT-001 Everyday editing | File and Edit menus, outline filter. Windows: Take from another project, Comments and labels |
| REQ-EDIT-002 Exact selection | Bar above the 3D view. Windows: Select by rule |
| REQ-EDIT-003 Local axes and exact placing | Windows: Local axes, Move and rotate, Joint, Load or boundary condition |
| REQ-EDIT-004 Values with names | Windows: Parameters, Load or boundary condition, Parameter sweep, Unit converter |
| REQ-EDIT-005 Repeated work without code | Windows: Macros, History |
| REQ-IMP-001 Any robot can be imported | Build page. Windows: Import |
| REQ-IMP-002 Assembly structure is kept | Build page: Another robot from URDF. Windows: Import report, Import |
| REQ-IMP-003 Originals are never changed | Build page: Room and imported objects. Mesh page: Repair: problems found. Windows: Project files |
| REQ-IMP-004 Whole environments can be loaded | File menu. Windows: Import environment, Environment, Starter library |
| REQ-IMP-005 Changed files can be refreshed | Windows: Refresh from file, Find missing files |
| REQ-OPEN-001 Start and stop anywhere | Window: Work on one file |
| REQ-OPEN-002 Everything can leave the platform | Windows: Export, Work on one file |
| REQ-REP-001 Problems are found and shown | Mesh page. Windows: Repair geometry |
| REQ-REP-002 Repairs are measured | Build page: Arm. Mesh page: Repair: problems found, Repair: what changed. Windows: Repair geometry |
| REQ-REP-003 Fluid spaces can be extracted | Mesh page: air around the Arm. Windows: Repair geometry |
| REQ-MESH-001 Each physics gets a suitable mesh | Mesh page |
| REQ-MESH-002 Bad meshes are stopped | Mesh page. Windows: Mesh quality, The mesh cannot be used |
| REQ-MESH-003 Mesh dependence can be tested | Mesh page. Windows: Mesh convergence |
| REQ-PHY-001 All physics areas are available | Physics page. Windows: Examples |
| REQ-PHY-002 Every feature of a tool is reachable | All pages. Windows: Meshers, Add physics, Contact, FEBio, Kratos, MOOSE, Project Chrono, FEniCSx, PETSc, MFEM, SUNDIALS, OpenFOAM, PFFDTD, Pyroomacoustics, Mitsuba 3, TouchSim, PyMC, FEBio: lift.feb, OpenFOAM: controlDict, Kratos: parameters, MOOSE: input.i, PETSc options, Reference |
| REQ-PHY-003 Detail is chosen per part | Physics page: Lift: holds and load. Windows: Joint |
| REQ-PHY-004 Users can write their own equations | Physics page. Windows: Equation editor, The equation cannot be solved yet |
| REQ-PHY-005 Contacts are suggested | Windows: Find contacts, Contact |
| REQ-TOOL-001 Every function of every tool | Tools menu. Windows: Tool functions for Gmsh and Mitsuba 3, all solver settings, Add filter, Settings files |
| REQ-DEV-001 Any device can be defined | Devices page. Windows: Nerve output, Sensor |
| REQ-DEV-002 Devices can be spread over the body | Devices page: Touch skin, Touch nerves in the hand. Windows: Sensor |
| REQ-DEV-003 The full signal path is modelled | Devices page. Windows: Nerve input, Circuit editor |
| REQ-DEV-004 Motion can be recorded or driven | Devices page. Windows: Computation and commands |
| REQ-HEAR-001 A sound can be followed to the nerve | Not drawn on its own yet. Windows: Sound at the ears, Nerve input |
| REQ-HEAR-002 Each link of hearing can be simple or exact | Not drawn on its own yet. Windows: Sensor, studies/lift.yaml |
| REQ-HEAR-003 Hearing results say what they rest on | Not drawn on its own yet. Windows: Compare runs |
| REQ-HEAR-004 Ear shapes stay apart | Windows: Export, Privacy and safety |
| REQ-ENV-001 Any environment can be used | Build page. Windows: Environment |
| REQ-ENV-002 Scenes are physical, not only visual | Build page: Room and imported objects. Windows: Environment, Material library, materials/muscle.yaml, PFFDTD: room.json |
| REQ-ENV-003 Sound sources can be loaded | Windows: Environment, Sound at the ears |
| REQ-ENV-004 Realistic places are ready to use | Windows: Starter library, Environment |
| REQ-RUN-001 Physics run alone or together | Study page. Windows: Coupling, preCICE: config.xml |
| REQ-RUN-002 Resources are checked first | Study page. Windows: Check before running, This study is too large for this computer, The disk is almost full, No suitable graphics card, Computing |
| REQ-RUN-003 Laptop and cluster give the same answer | Study page. Windows: Parameter sweep, Jobs and clusters, Cluster settings, lab-cluster.yaml, The cluster refused the job |
| REQ-RUN-004 Long runs can continue | Study page: Running. Windows: Run monitor, Jobs and clusters, Job script, Slurm, FEBio ended without a message, The cluster does not answer, The result file is not complete |
| REQ-RUN-005 Failures are explained | All pages. Windows: studies/lift.yaml, The file could not be read completely, The solver stopped at 0.22 s, Two solvers do not agree, A settings file has a mistake, A material could not be converted |
| REQ-RUN-006 Results are chosen and followed | Study page. Windows: Results to store, Live values |
| REQ-VIEW-001 Results can be explored in full | All pages. Windows: Add filter, Plot |
| REQ-VIEW-002 What the robot hears can be played | Results page: Sound in the room. Render page: Working view. Windows: Sound at the ears |
| REQ-VIEW-003 What the robot sees can be rendered | Render page. Windows: Camera and lens |
| REQ-VIEW-004 Realistic images can be rendered | Render page. Windows: Mitsuba: scene.xml, Light |
| REQ-VIEW-005 Realism is measured, not claimed | Render page: Finished picture. Windows: Compare with a photograph |
| REQ-VIEW-006 The view is easy to control | View menu, bar above the 3D view. Windows: Saved views |
| REQ-VIEW-007 Results are found and labelled | Windows: Find by value, Comments and labels, Save picture |
| REQ-WLD-001 The robot can be stepped through a realistic place | World page |
| REQ-WLD-002 The robot reacts to what it senses | World page. Windows: Computation and commands |
| REQ-WLD-003 Rooms and streets can be large | World page: Robot in a room, Robot in a street |
| REQ-FIT-001 Runs can be compared | Results page. Windows: Compare runs |
| REQ-FIT-002 Parameters can be fitted to data | Results page. Windows: Fit to measurement |
| REQ-FIT-003 Unreliable fits are flagged | Windows: The data cannot decide this value, Fit to measurement |
| REQ-OUT-001 Results can be repeated | Results page. Render page: Finished picture. Windows: Package project, Result checks, Report, Updates |
| REQ-OUT-002 Private work stays private | Devices page: From touch to muscle. Windows: New project, Export, Computation and commands, Tool manager, Privacy and safety, Report a problem |
| REQ-OUT-003 Exports use open formats | Windows: Export |
| REQ-OUT-004 Opening a project is safe | Windows: Do you trust this project?, A plugin stopped working, The tool was not installed, Installing, Plugins, Privacy and safety |

## Pages and their states

| Page | States |
|---|---|
| Build | Arm, Room and imported objects, Another robot from URDF, Empty project, Importing, Import failed, Blender not installed |
| Mesh | Finished mesh, Repair: problems found, Repair: what changed, Air around the arm, No mesh yet, Meshing, Mesh refused, Gmsh not installed |
| Physics | Lift: holds and load, Contact: hand on table, No physics yet, Reading a feature list, Units do not agree, FEBio not installed |
| Devices | Touch skin, Touch nerves in the hand, From touch to muscle, Eyes and ears, No devices yet, Calculating spikes, Sensor with nothing to measure, TouchSim not installed |
| Study | Steps as a list, Steps as a diagram, No study yet, Running, Solver stopped, PFFDTD not installed |
| Results | Muscle stress, Pressure in a fingertip, Heat in body and air, Air and dust, Sound in the room, Natural vibration, Nerve activity, Four views at once, No results yet, Loading a large result, Result file damaged, Result from a missing tool |
| World | Robot in a room, Robot in a street, Going back and trying again, No world yet, Working out one step, Rule gave an impossible command, Robot cannot see |
| Render | Working view, Finished picture, What the robot sees, No camera yet, Rendering, Material not converted, Mitsuba cannot start |

## Windows

| Group | Windows |
|---|---|
| Start and files | Start screen, While starting, First start, New project, Open project, Do you trust this project?, Project files, Import report, Import, Work on one file, Export, Package project, Unsaved work found, History, Examples, Refresh from file, Find missing files, Take from another project, Project settings, Comments and labels, Save picture |
| Shapes and mesh | Add part, Joint, Import environment, Environment, Starter library, Repair geometry, Meshers, Fibre directions, Mesh quality, Refinement study, Select by rule, Move and rotate, Local axes |
| Physics and materials | Add physics, Load or boundary condition, Contact, Material editor, Material library, Equation editor, Parameters, Find contacts |
| Nerves and devices | Nerve input, Computation and commands, Nerve output, Sensor, Circuit editor |
| Solver settings | FEBio, Kratos, MOOSE, Project Chrono, FEniCSx, PETSc, MFEM, SUNDIALS, OpenFOAM, PFFDTD, Pyroomacoustics, Mitsuba 3, TouchSim, PyMC |
| Studies, runs, and clusters | Check before running, Coupling, Parameter sweep, Run monitor, Jobs and clusters, Cluster settings, Job details, Results to store, Live values, Notifications |
| Settings files | project.yaml, studies/lift.yaml, materials/muscle.yaml, lab-cluster.yaml, Job script, Slurm, FEBio: lift.feb, OpenFOAM: controlDict, preCICE: config.xml, Kratos: parameters, MOOSE: input.i, PETSc options, PFFDTD: room.json, Mitsuba: scene.xml |
| Error messages | The file could not be read completely, The mesh cannot be used, The solver stopped at 0.22 s, Two solvers do not agree, FEBio ended without a message, This study is too large for this computer, The disk is almost full, No suitable graphics card, The cluster does not answer, The cluster refused the job, Two tools do not fit together, A settings file has a mistake, A plugin stopped working, The equation cannot be solved yet, The data cannot decide this value, The result file is not complete, A material could not be converted, Mitsuba cannot start its fast mode, The tool was not installed, No connection for the download |
| Results, sound, and pictures | Add filter, Plot, Compare runs, Result checks, Fit to measurement, Report, Sound at the ears, Camera and lens, Light, Render animation, Compare with a photograph, Find by value, Saved views |
| Tools and plugins | Tool functions: Gmsh, Tool functions: Mitsuba 3, Tool manager, Installing, Plugins, Macros, Find a faulty plugin, Unit converter |
| Settings | Appearance, Files and saving, Units, Computing, 3D view and mouse, Keyboard, Accessibility, Privacy and safety, Updates, Mesh and physics, Results and reports, Sound output, Notifications, Network, Other programs, Logs |
| Help | Guides, Reference, Quick keys, System check, Command line, Report a problem, Licences, About, What's new |
