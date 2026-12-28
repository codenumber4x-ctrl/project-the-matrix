<!-- Written by build_modules.py from source/. Change the source, not this page. -->

# Compared menus and settings

We compared our menus, settings, and tools with ANSYS, Blender, Unreal, COMSOL, ParaView, and VS Code
in December 2026. These items were missing. Each now has a place in the window, a function, a
requirement, and a test.

| Item | Seen in | Window or menu | Commands | Functions | Requirement | Test | When |
|---|---|---|---|---|---|---|---|
| Save, revert, delete, duplicate, select all | [COMSOL: Save, Revert to Saved, Duplicate](https://doc.comsol.com/6.4/doc/com.comsol.help.comsol/comsol_ref_environment.18.09.html) | Save, Revert to saved, Duplicate, Delete, Select all | `SaveProject`, `RevertProject`, `DuplicateItem`, `DeleteItem` | [`project.save_project`](../modules/core.md#project), [`project.revert`](../modules/core.md#project), [`project.duplicate`](../modules/core.md#project), [`project.apply_change`](../modules/core.md#project) | {need}`REQ-EDIT-001` | {need}`TST-EDIT-101` | First |
| Refresh a changed CAD file, keep regions and loads | [ANSYS: Refresh All Data](https://ansyshelp.ansys.com/public/Views/Secured/corp/v261/en/wb_sim/ds_menu_file.html) | Refresh from file | `RefreshFile` | [`importers.refresh_file`](../modules/geometry.md#importers), [`importers.match_regions`](../modules/geometry.md#importers) | {need}`REQ-IMP-005` | {need}`TST-EDIT-108` | First |
| Pick filter, box, and lasso | [ANSYS: Mode, Smart Select](https://ansyshelp.ansys.com/public/Views/Secured/corp/v261/en/wb_sim/ds_Graphics_Toolbar.html) | Pick: part, Click | `NameRegion` | [`view_tools.set_pick`](../modules/desktop.md#view-tools), [`view_tools.select_area`](../modules/desktop.md#view-tools) | {need}`REQ-EDIT-002` | {need}`TST-EDIT-103` | First |
| Grow, invert, and select by rule | [ANSYS: Selection tab](https://ansyshelp.ansys.com/public/Views/Secured/corp/v261/en/wb_sim/ds_Ribbon_Selection_tab.html) | Select by rule | `NameRegion` | [`selection.select_by_rule`](../modules/geometry.md#selection), [`selection.grow`](../modules/geometry.md#selection), [`parts.name_region`](../modules/geometry.md#parts), [`importers.match_regions`](../modules/geometry.md#importers) | {need}`REQ-EDIT-002` | {need}`TST-EDIT-103` | First |
| Local axes | [ANSYS: Coordinate System](https://ansyshelp.ansys.com/public/Views/Secured/corp/v261/en/wb_sim/ds_Ribbon_Home_tab.html) | Local axes | `AddAxes` | [`parts.make_axes`](../modules/geometry.md#parts) | {need}`REQ-EDIT-003` | {need}`TST-EDIT-104` | First |
| Parameters with formulas | [COMSOL: Parameters](https://doc.comsol.com/6.4/doc/com.comsol.help.chem/chem_introduction.02.07.html) | Parameters | `SetParameter` | [`parameters.set_parameter`](../modules/core.md#parameters), [`parameters.where_used`](../modules/core.md#parameters), [`parameters.load_table`](../modules/core.md#parameters) | {need}`REQ-EDIT-004` | {need}`TST-EDIT-106` | First |
| Choose which results to store | [ANSYS: Output Controls](https://ansyshelp.ansys.com/public/Views/Secured/corp/v261/en/wb_sim/ds_solution_ctrlpanel.html) | Results to store | `ChooseOutputs` | [`study.list_outputs`](../modules/engine.md#study), [`project.apply_change`](../modules/core.md#project) | {need}`REQ-RUN-006` | {need}`TST-VIEW-104` | First |
| Show, hide, see-through, wireframe, show mesh | [ANSYS: Display tab](https://ansyshelp.ansys.com/public/Views/Secured/corp/v261/en/wb_sim/ds_Ribbon_Display_tab.html) | Solid, Hide, Show all, Wireframe, Show mesh | None, the project does not change | [`view_tools.set_style`](../modules/desktop.md#view-tools), [`view_tools.set_visibility`](../modules/desktop.md#view-tools) | {need}`REQ-VIEW-006` | {need}`TST-VIEW-101` | First |
| Fit all, zoom to selection, previous view | [ANSYS: Zoom To Fit, Zoom To Selection](https://ansyshelp.ansys.com/public/Views/Secured/corp/v261/en/wb_sim/ds_Graphics_Toolbar.html) | Fit all, Zoom to selection, Previous view | None, the project does not change | [`view_tools.fit`](../modules/desktop.md#view-tools), [`view_tools.previous_view`](../modules/desktop.md#view-tools) | {need}`REQ-VIEW-006` | {need}`TST-VIEW-101` | First |
| Live values during a run | [COMSOL: Probes](https://doc.comsol.com/5.6/doc/com.comsol.help.comsol/comsol_ref_definitions.17.100.html) | Live values | `FollowValues` | [`service.watch_values`](../modules/engine.md#service), [`jobs.live_values`](../modules/engine.md#jobs) | {need}`REQ-RUN-006` | {need}`TST-VIEW-105` | Next |
| Find contacts | [ANSYS: Auto Detect Contact](https://ansyshelp.ansys.com/public/Views/Secured/corp/v261/en/wb_sim/ds_contact_ctrlpanel.html) | Find contacts | `FindContacts` | [`parts.find_contacts`](../modules/geometry.md#parts), [`project.apply_change`](../modules/core.md#project) | {need}`REQ-PHY-005` | {need}`TST-EDIT-110` | Next |
| Suppress an item | [ANSYS: Suppressing Objects](https://ansyshelp.ansys.com/public/Views/Secured/corp/v261/en/wb_sim/ds_Tree_Outline.html) | Suppress | `SuppressItem` | [`project.suppress`](../modules/core.md#project) | {need}`REQ-EDIT-001` | {need}`TST-EDIT-101` | Next |
| Outline filter, groups, and tags | [ANSYS: Tree Outline](https://ansyshelp.ansys.com/public/Views/Secured/corp/v261/en/wb_sim/ds_Tree_Outline.html) | Filter: name, or kind: state: tag: | `TagItem` | [`pages.filter_outline`](../modules/desktop.md#pages) | {need}`REQ-EDIT-001` | {need}`TST-EDIT-101` | Next |
| Saved views | [ANSYS: Manage Views](https://ansyshelp.ansys.com/public/Views/Secured/corp/v261/en/wb_sim/ds_Ribbon_Home_tab.html) | Saved views | `SaveView` | [`view_tools.save_view`](../modules/desktop.md#view-tools), [`view_tools.go_to_view`](../modules/desktop.md#view-tools), [`view_tools.link_views`](../modules/desktop.md#view-tools), [`view_tools.open_window`](../modules/desktop.md#view-tools) | {need}`REQ-VIEW-006` | {need}`TST-VIEW-102` | Next |
| Move and rotate handles with snapping | [Unreal: Transform & Snapping](https://dev.epicgames.com/documentation/en-us/unreal-engine/viewport-toolbar) | Move and rotate | `MoveItem` | [`view_tools.show_handles`](../modules/desktop.md#view-tools), [`scene.place`](../modules/core.md#scene), [`scene.snap`](../modules/core.md#scene) | {need}`REQ-EDIT-003` | {need}`TST-EDIT-105` | Next |
| Linked views | [ANSYS: Sync Viewports](https://ansyshelp.ansys.com/public/Views/Secured/corp/v261/en/wb_sim/ds_Graphics_Toolbar.html) | Saved views | `SaveView` | [`view_tools.save_view`](../modules/desktop.md#view-tools), [`view_tools.go_to_view`](../modules/desktop.md#view-tools), [`view_tools.link_views`](../modules/desktop.md#view-tools), [`view_tools.open_window`](../modules/desktop.md#view-tools) | {need}`REQ-VIEW-006` | {need}`TST-VIEW-101` | Next |
| Find results by value, plot over time | [ParaView: Find Data, Plot Selection Over Time](https://docs.paraview.org/en/latest/UsersGuide/selectingData.html) | Find by value | `FindValues` | [`reader.find_values`](../modules/results.md#reader), [`selection.select_by_result`](../modules/geometry.md#selection) | {need}`REQ-VIEW-007` | {need}`TST-VIEW-103` | Next |
| Comments and labels | [ANSYS: Comment; ParaView: Annotate Time](https://docs.paraview.org/en/latest/ReferenceManual/annotations.html) | Comments and labels | `AddComment` | [`project.add_comment`](../modules/core.md#project), [`view3d.show_label`](../modules/desktop.md#view3d) | {need}`REQ-VIEW-007` | {need}`TST-EDIT-101` | Next |
| Save a view as a picture | [ParaView: Save Screenshot](https://docs.paraview.org/en/latest/UsersGuide/savingResults.html) | Save picture | `SavePicture` | [`view3d.save_picture`](../modules/desktop.md#view3d), [`plots.export_table`](../modules/desktop.md#plots) | {need}`REQ-VIEW-007` | {need}`TST-VIEW-102` | Next |
| Macros and own buttons | [ParaView: Macros; ANSYS: User Buttons](https://docs.paraview.org/en/latest/UsersGuide/savingResults.html) | Macros | `RunMacro` | [`macros.record`](../modules/desktop.md#macros), [`macros.run_macro`](../modules/desktop.md#macros), [`macros.add_button`](../modules/desktop.md#macros) | {need}`REQ-EDIT-005` | {need}`TST-EDIT-107` | Next |
| Find missing files | [Blender: Find Missing Files](https://github.com/blender/blender/blob/main/scripts/startup/bl_ui/space_topbar.py) | Find missing files | `FindMissingFiles` | [`files.find_missing`](../modules/core.md#files), [`files.find_again`](../modules/core.md#files) | {need}`REQ-IMP-005` | {need}`TST-EDIT-109` | Next |
| Take items from another project | [Blender: Append, Link](https://github.com/blender/blender/blob/main/scripts/startup/bl_ui/space_topbar.py) | Take from another project | `TakeItems` | [`project.take_from`](../modules/core.md#project) | {need}`REQ-EDIT-001` | {need}`TST-EDIT-102` | Next |
| Proxy and certificate | [VS Code: http.proxy](https://code.visualstudio.com/docs/setup/network) | Network, No connection for the download | `TestNetwork` | [`network.test_connection`](../modules/manager.md#network), [`problems.show_error`](../modules/desktop.md#problems) | {need}`REQ-START-007` | {need}`TST-SET-104` | Next |
| Start with plugins off, find the faulty one | [VS Code: Extension Bisect](https://code.visualstudio.com/docs/configure/extensions/extension-marketplace) | Find a faulty plugin | `FindFaultyPlugin`, `TurnOffPlugin` | [`app.start_without_plugins`](../modules/desktop.md#app), [`plugins.find_faulty`](../modules/manager.md#plugins) | {need}`REQ-START-007` | {need}`TST-SET-105` | Next |
| Notifications, do not disturb, email | [VS Code: Notifications](https://code.visualstudio.com/docs/getstarted/userinterface) | Notifications, Notifications | None, the project does not change | [`notices.show_notice`](../modules/desktop.md#notices), [`notices.open_notice`](../modules/desktop.md#notices), [`settings.write_setting`](../modules/core.md#settings) | {need}`REQ-START-007` | {need}`TST-SET-103` | Next |
| Second window | [Blender: New Window](https://github.com/blender/blender/blob/main/scripts/startup/bl_ui/space_topbar.py) | Saved views, New window | `SaveView` | [`view_tools.open_window`](../modules/desktop.md#view-tools) | {need}`REQ-VIEW-006` | {need}`TST-VIEW-101` | Next |
| Log folder, detail, and days kept | [ANSYS: Journals and Logs](https://ansyshelp.ansys.com/public/Views/Secured/corp/v251/en/wb2_help/wb2h_optionsjournlogs.html) | Logs | None, the project does not change | [`logs.collect`](../modules/core.md#logs), [`logs.clean_logs`](../modules/core.md#logs) | {need}`REQ-START-007` | {need}`TST-SET-105` | Next |
| Adjust or repeat the last action | [Blender: Adjust Last Operation, Repeat Last](https://github.com/blender/blender/blob/main/scripts/startup/bl_ui/space_topbar.py) | Repeat last action, Adjust last action... | `RepeatAction` | [`history.repeat`](../modules/core.md#history), [`forms.build_form`](../modules/desktop.md#forms) | {need}`REQ-EDIT-001` | {need}`TST-EDIT-111` | Later |
| Exploded view | [ANSYS: Explode](https://ansyshelp.ansys.com/public/Views/Secured/corp/v261/en/wb_sim/ds_Ribbon_Display_tab.html) | Saved views, Exploded view | None, the project does not change | [`view_tools.take_apart`](../modules/desktop.md#view-tools) | {need}`REQ-VIEW-006` | {need}`TST-VIEW-101` | Later |
| Unit converter | [ANSYS: Unit Converter](https://ansyshelp.ansys.com/public/Views/Secured/corp/v261/en/wb_sim/ds_Ribbon_Home_tab.html) | Unit converter | `ConvertUnit` | [`units.parse_quantity`](../modules/core.md#units), [`units.convert`](../modules/core.md#units) | {need}`REQ-EDIT-004` | {need}`TST-EDIT-106` | Later |
| What's new | [ANSYS: What's New](https://ansyshelp.ansys.com/public/Views/Secured/corp/v261/en/wb_sim/ds_menu_file.html) | What's new | None, the project does not change | [`layout.show_news`](../modules/desktop.md#layout) | {need}`REQ-START-006` | {need}`TST-SET-101` | Later |

**First** means before deliverable 2 ends, because daily work needs it. **Next** follows in the same
stage where time allows. **Later** waits for a later version.

## Settings added

| Settings | Page |
|---|---|
| Search, only changed, reset one, import, export, user or project | Files and saving |
| Digits, background, date, recent projects, status bar, explanations | Appearance |
| Automatic save time, undo steps, temporary folder, old runs, save around a run | Files and saving |
| Graphics card, default place, cores for viewing, cluster checks, restart points | Computing |
| Zoom direction, turning point, wheel, speed, touchpad, 3D mouse | 3D view and mouse |
| Double keys are shown; key sets can be loaded and saved | Keyboard |
| Trusted folders | Privacy and safety |
| Plugin updates | Updates |
| Default mesher, sizes, contact, and solving limits | Mesh and physics |
| Colours, ranges, tables, pictures, and paper | Results and reports |
| Sound device, rate, and loudness limit | Sound output |
| When and how to be told | Notifications |
| Proxy, certificate, limits, internal copy | Network |
| Programs that open files | Other programs |
| Log detail, folder, and days | Logs |
| Description, author, licence, solver, and place of one project | Project settings |

## Left out on purpose

| Item | Reason |
|---|---|
| Play modes, consoles, multiplayer | For games |
| Sculpting, drawing, video editing | For art |
| Licence servers | We are open source |
| Sign-in and settings kept online | Works against offline use and privacy |
| Virtual reality and stereo view | Little use in engineering now |

## Limits of the comparison

Blender's manual refused automatic reading, so its official source code was used. Only public ANSYS
pages were read. Fusion and SolidWorks were not checked, and no item relies on Abaqus.

## Designs

```{spec} Editing through commands
:id: DES-EDIT-001
:status: approved
:links: REQ-EDIT-001, REQ-IMP-005

Save, revert, duplicate, suppress, tag, comment, take, and refresh are commands in the core, so each
has an undo and works in all three interfaces. Refresh matches regions by place, size, and direction.
```

```{spec} One selection service
:id: DES-EDIT-002
:status: approved
:links: REQ-EDIT-002, REQ-PHY-005

The geometry worker answers every selection by area, rule, or value. The same rule finds the region
again after a new import. Contact search uses it to list close surfaces.
```

```{spec} Axes belong to parts
:id: DES-EDIT-003
:status: approved
:links: REQ-EDIT-003

Local axes are stored with a part and move with it. Joints, loads, placing, and results refer to
them by ID.
```

```{spec} One kind of parameter
:id: DES-EDIT-004
:status: approved
:links: REQ-EDIT-004

Fields, sweeps, and fits use the same parameter record. Formulas are worked out in the core with
their units, before a solver sees them.
```

```{spec} Macros are Python scripts
:id: DES-EDIT-005
:status: approved
:links: REQ-EDIT-005

A macro is made from the history and saved as an ordinary script. It runs from a key, a button, or
the command line.
```

```{spec} View state apart from the model
:id: DES-VIEW-001
:status: approved
:links: REQ-VIEW-006, REQ-VIEW-007

What is hidden, see-through, or taken apart belongs to the view and never to the project's parts.
Saved views hold camera, hidden parts, colours, and time.
```

```{spec} Chosen and live values
:id: DES-RUN-007
:status: approved
:links: REQ-RUN-006

A study lists the values to store. Those needed by a sensor, check, or fit are added by themselves.
Live values come from the result reader after each step.
```

```{spec} One settings store with levels
:id: DES-SET-001
:status: approved
:links: REQ-START-006

All settings pages read one store with levels: default, cluster, user, project, study, command line.
Each shows which level set the value, and can be reset alone.
```

```{spec} Messages, logs, and connections
:id: DES-SET-002
:status: approved
:links: REQ-START-007

One module sends messages, one writes logs, and one makes connections. Email is off until set up and
carries only a run's name and state. Certificates are always checked.
```
