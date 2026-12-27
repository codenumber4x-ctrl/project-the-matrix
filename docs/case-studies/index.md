# Case studies

What we studied, what we take, and what we avoid. Sources are at the end of each section. Single
menu items and settings are in [compared menus](../interfaces/compared-menus.md).

## ANSYS Workbench

**Take:** linked studies, so one result feeds the next; a status icon on every item;
engineering data with sources. **Avoid:** a project folder that users must not touch.

[File management](https://ansyshelp.ansys.com/public/views/secured/corp/v251/en/wb2_help/wb2h_saving_managing_project_files.html),
[outline icons](https://ansyshelp.ansys.com/public/Views/Secured/corp/v271/en/wb_sim/ds_Outline_Conventions.html)

## Blender

**Take:** one data model behind GUI and Python; every action is a named operator; clear
code layers; published interface rules. **Avoid:** a steep start for new users, which our
guided settings address.

[Code layout](https://developer.blender.org/docs/features/code_layout/),
[interface guidelines](https://developer.blender.org/docs/features/interface/human_interface_guidelines/),
[learnability study](https://www.mdpi.com/2073-431X/15/11/839)

## DaVinci Resolve

**Take:** pages in the order of the work, all acting on one project. **Avoid:** hiding
where files are.

[Pages explained](https://www.tourboxtech.com/en/news/davinci-resolve-pages-explained.html),
[beginner's guide](https://documents.blackmagicdesign.com/UserManuals/DaVinci-Resolve-20-Beginners-Guide.pdf)

## Unreal Engine

**Take:** a plugin system that can add almost anything; node editors where a chain is
easier to draw than write. **Avoid:** real-time shortcuts in physics.

[Editor interface](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-editor-interface)

## VS Code

**Take:** extensions run in a separate process, so a faulty one does not freeze the
window; command search. **Avoid:** its web-based window, since ours is native.

[Extension host](https://code.visualstudio.com/api/advanced-topics/extension-host)

## SALOME

The closest open-source relative: CAD, meshing, coupling, and ParaView-based results in one
Qt desktop application. **Take:** proof that this combination works. **Study further:** how
it joins its modules and shares data between them.

[About SALOME](https://www.salome-platform.org/)

## SimScale

**Take:** a set-up tree that leads the user through a study. **Avoid:** browser-only use.

[Simulation set-up](https://www.simscale.com/docs/simulation-setup/)

## ParaView

**Take:** its libraries, filters, client and server split, and recording of actions as
Python.

[Custom applications](https://www.paraview.org/Wiki/Writing_Custom_Applications),
[remote use](https://docs.paraview.org/en/latest/ReferenceManual/parallelDataVisualization.html)

## Z-Twin

A 2026 preprint that simulates Z-Anatomy leg muscles as 3D tissue: 80 muscle-tendon units
and 290,652 elements on one GPU. **Take:** its method for fibre directions. **Differences:**
its bones are rigid, it has no skin, and it uses a MuJoCo-based reduced model, which we do
not.

[Paper](https://arxiv.org/abs/2612.05768)

## Robot simulators: Isaac Sim and Genesis

**Take:** ideas for scene and sensor set-up. **Avoid:** their main aim, which is fast
training rather than detailed stress and heat. Building on NVIDIA's Omniverse Kit would
also restrict how we may distribute the platform.

[Isaac Sim licence questions](https://docs.isaacsim.omniverse.nvidia.com/6.0.0/common/license-faq.html),
[Genesis](https://github.com/Genesis-Embodied-AI/genesis-world)
