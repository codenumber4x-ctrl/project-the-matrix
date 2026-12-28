<!-- Written by build_modules.py from source/. Change the source, not this page. -->

# Commands

Every action, and how to reach it in all three ways. The names of commands are proposals.


## Project

| Command | Inputs | Way back | Command line | Python | Windows | Functions |
|---|---|---|---|---|---|---|
| `NewProject` | path, name, start_from | delete folder, asked first | `matrix new NAME` | `mx.new(path)` | New project, First start | [`project.create_project`](core.md#project) |
| `OpenProject` | path, autosave | not needed | `matrix FILE` | `mx.open(path)` | Open project, Start screen, While starting, Unsaved work found | [`app.open_project_window`](desktop.md#app), [`project.open_project`](core.md#project) |
| `TrustProject` | path, trusted | yes | `matrix trust PATH` | `project.trust()` | Do you trust this project? | [`trust.trust_project`](core.md#trust) |
| `SaveProject` | none | not needed | `automatic after each command` | `project.save()` | Files and saving, Main window | [`project.save_project`](core.md#project) |
| `RevertProject` | none | yes, from the history | `matrix revert` | `project.revert()` | Main window | [`project.revert`](core.md#project) |
| `DuplicateItem` | item, name | yes | `matrix duplicate lift lift-heavy` | `item.duplicate(name)` | Main window | [`project.duplicate`](core.md#project) |
| `SuppressItem` | item, on | yes | `matrix suppress ITEM` | `item.suppressed = True` | Main window | [`project.suppress`](core.md#project) |
| `TagItem` | item, tags | yes | `matrix tag ITEM left` | `item.tags = [...]` | Main window | [`project.set_tags`](core.md#project), [`pages.filter_outline`](desktop.md#pages) |
| `AddComment` | item, text, time, show | yes | `matrix comment ITEM TEXT` | `item.comment(text)` | Comments and labels | [`project.add_comment`](core.md#project), [`view3d.show_label`](desktop.md#view3d) |
| `TakeItems` | project, items, how, if_exists | yes | `matrix take one-muscle.matrix biceps` | `project.take(path, items)` | Take from another project | [`project.take_from`](core.md#project) |
| `FindMissingFiles` | folder | yes | `matrix find-files FOLDER` | `project.find_files(folder)` | Find missing files | [`files.find_missing`](core.md#files), [`files.find_again`](core.md#files) |
| `SetParameter` | name, value, meaning, table | yes | `matrix set hand_load=20N` | `project.parameters[name] = value` | Parameters | [`parameters.set_parameter`](core.md#parameters), [`parameters.where_used`](core.md#parameters), [`parameters.load_table`](core.md#parameters) |
| `SetProjectSettings` | name, description, author, licence, private, units, solver, settings | yes | `matrix set project.author=NAME` | `project.settings.author = ...` | Project settings | [`project.apply_change`](core.md#project), [`registry.compare_lock`](manager.md#registry), [`trust.trust_project`](core.md#trust) |
| `ShowInfo` | none | not needed | `matrix info` | `project.info()` | Project files | [`project.list_items`](core.md#project) |
| `SetValue` | item, name, value | yes | `matrix set ITEM.NAME=VALUE` | `item.name = value` | project.yaml, studies/lift.yaml, materials/muscle.yaml | [`commands.execute`](core.md#commands), [`project.apply_change`](core.md#project) |
| `RenameItem` | item, name | yes | `matrix rename ITEM NAME` | `item.rename(name)` | Main window | [`project.apply_change`](core.md#project) |
| `DeleteItem` | item | yes | `matrix delete ITEM` | `item.delete()` | Main window | [`project.apply_change`](core.md#project) |
| `Undo, Redo` | steps | yes | `matrix undo 3, matrix redo 3` | `project.undo(3)` | History | [`commands.undo`](core.md#commands), [`commands.redo`](core.md#commands) |
| `RepeatAction` | item, or other values | yes | `matrix history --repeat` | `project.repeat(...)` | Main window | [`history.repeat`](core.md#history) |
| `ShowHistory` | first, last, as_python, compare | not needed | `matrix history --as-python` | `project.history()` | History | [`history.as_python`](core.md#history), [`history.compare`](core.md#history) |
| `PackageProject` | target, what to include | delete file | `matrix package` | `project.package()` | Package project | [`report.make_package`](analysis.md#report), [`report.test_package`](analysis.md#report) |
| `OpenExample` | name | delete folder | `matrix new NAME --example lift` | `mx.example(name)` | Examples | [`project.create_project`](core.md#project) |

## One file, no project

| Command | Inputs | Way back | Command line | Python | Windows | Functions |
|---|---|---|---|---|---|---|
| `MeshFile` | source, target, units, size, max_change, mesher, options, cores, limit | delete file | `matrix mesh scan.stl -o scan.msh` | `mx.mesh(source, target)` | Work on one file, Import, Meshers | [`single_file.mesh_file`](geometry.md#single-file) |
| `RepairFile` | source, target, units, join, largest_hole, smallest_piece, max_change | delete file | `matrix repair scan.stl -o clean.stl` | `mx.repair(source, target)` | Work on one file, Repair geometry | [`single_file.repair_file`](geometry.md#single-file) |
| `ConvertFile` | source, target, units, to_units, version, fineness | delete file | `matrix convert room.fbx room.usda` | `mx.convert(source, target)` | Work on one file, Export | [`single_file.convert_file`](geometry.md#single-file) |
| `CheckFile` | source, units | not needed | `matrix check part.msh` | `mx.check(source)` | Work on one file, Mesh quality | [`single_file.check_file`](geometry.md#single-file) |
| `SolveFile` | file, tool | delete run | `matrix exec febio -- -i lift.feb` | `mx.solve(file, tool)` | Work on one file, FEBio: lift.feb, OpenFOAM: controlDict, Kratos: parameters, MOOSE: input.i | [`file_api.solve`](python.md#file-api) |
| `ViewFile` | file | not needed | `matrix view flow.vtu` | `mx.show(file)` | Work on one file, Import | [`file_api.show`](python.md#file-api) |

## Shapes, robots, and environments

| Command | Inputs | Way back | Command line | Python | Windows | Functions |
|---|---|---|---|---|---|---|
| `ImportFile` | path, units, kind, name, fineness | yes | `matrix import FILE` | `project.import_file(path)` | Import, Import report | [`importers.import_file`](geometry.md#importers), [`importers.report_import`](geometry.md#importers), [`repair.find_problems`](geometry.md#repair) |
| `ImportEnvironment` | path, units, what to load | yes | `matrix import FILE --as environment` | `project.import_file(path, kind="environment")` | Import environment, Environment | [`importers.read_scene`](geometry.md#importers), [`environment.find_gaps`](geometry.md#environment), [`environment.suggest_material`](geometry.md#environment) |
| `AddLibraryItem` | item, place | yes | `matrix library add ITEM` | `project.library.add(item)` | Starter library | [`starter.search`](manager.md#starter), [`starter.place_item`](manager.md#starter), [`starter.check_card`](manager.md#starter) |
| `RefreshFile` | item | yes | `matrix refresh ITEM` | `part.refresh()` | Refresh from file | [`importers.refresh_file`](geometry.md#importers), [`importers.match_regions`](geometry.md#importers) |
| `AddShape` | kind, sizes | yes | `matrix add box --size 1,1,1` | `project.add_box(...)` | Add part | [`parts.make_shape`](geometry.md#parts) |
| `CombineShapes` | a, b, how | yes | `matrix combine A B --cut` | `mx.cut(a, b)` | Add part | [`parts.combine`](geometry.md#parts) |
| `MoveItem` | item, pose | yes | `matrix move ITEM ...` | `item.pose = ...` | Move and rotate | [`view_tools.show_handles`](desktop.md#view-tools), [`scene.place`](core.md#scene), [`scene.snap`](core.md#scene) |
| `AddAxes` | item, how | yes | `matrix axes add NAME --on PART` | `part.add_axes(...)` | Local axes | [`parts.make_axes`](geometry.md#parts) |
| `AddJoint` | a, b, kind, limits | yes | `matrix joint A B --kind hinge` | `project.add_joint(...)` | Joint | [`parts.add_joint`](geometry.md#parts) |
| `MakeAirSpace` | parts, box | yes | `matrix add air ROOM` | `project.add_air(...)` | Add part | [`parts.make_fluid_space`](geometry.md#parts) |
| `NameRegion` | part, name, faces, kind | yes | `matrix region add PART NAME RULES` | `part.name_region(name, rules)` | Load or boundary condition, Select by rule | [`selection.select_by_rule`](geometry.md#selection), [`selection.grow`](geometry.md#selection), [`parts.name_region`](geometry.md#parts) |
| `MeasureRegion` | region, part, faces, kind, corners | not needed | `matrix region show REGION` | `region.measure()` | Select by rule | [`selection.select_by_rule`](geometry.md#selection), [`importers.match_regions`](geometry.md#importers) |
| `SetAir` | temperature, humidity, wind, dust | yes | `matrix set room.air.wind=1m/s` | `project.air.wind = ...` | Environment | [`project.apply_change`](core.md#project) |
| `ExportItem` | item, target, units, version | delete file | `matrix export ITEM FILE` | `project.export_file(item, path)` | Export | [`exporters.export_file`](geometry.md#exporters), [`exporters.export_scene`](geometry.md#exporters), [`exporters.export_mesh`](geometry.md#exporters), [`exporters.export_results`](geometry.md#exporters), [`exporters.export_solver_case`](geometry.md#exporters) |

## Repair and mesh

| Command | Inputs | Way back | Command line | Python | Windows | Functions |
|---|---|---|---|---|---|---|
| `RepairGeometry` | parts, join, largest_hole, smallest_piece, max_change | yes | `matrix repair --max-change 1mm` | `part.repair(...)` | Repair geometry | [`repair.repair_shape`](geometry.md#repair), [`repair.measure_change`](geometry.md#repair) |
| `GenerateMesh` | parts, again, size, max_change, mesher, options, cores, limit | yes | `matrix mesh` | `part.mesh(...)` | Meshers, Mesh quality | [`meshing.make_mesh`](geometry.md#meshing), [`meshing.check_quality`](geometry.md#meshing) |
| `ImportMesh` | path, part, units | yes | `matrix import part.msh` | `project.import_file(path)` | Import | [`mesh_input.read_mesh`](geometry.md#mesh-input) |
| `MeshAgain` | mesh, size, max_change, mesher, options, cores, limit | yes | `matrix mesh PART --again` | `mesh.again(...)` | Meshers | [`mesh_input.surface_of`](geometry.md#mesh-input), [`meshing.make_mesh`](geometry.md#meshing) |
| `MakeFibres` | muscle, start, end | yes | `matrix fibres biceps` | `muscle.make_fibres()` | Fibre directions | [`fibres.make_fibres`](geometry.md#fibres), [`fibres.measure_fibres`](geometry.md#fibres) |
| `MeshConvergence` | study, sizes | delete runs | `matrix sweep STUDY --mesh 4mm,3mm,2mm` | `study.refine(...)` | Refinement study | [`study.refine_study`](engine.md#study), [`balance.estimate_error`](results.md#balance) |

## Physics and materials

| Command | Inputs | Way back | Command line | Python | Windows | Functions |
|---|---|---|---|---|---|---|
| `AddPhysics` | study, feature, region, values, name, step, always | yes | `matrix study feature STUDY FEATURE NAME=VALUE --region REGION` | `study.add_physics(feature, region)` | Add physics | [`catalogue.list_features`](adapters.md#catalogue), [`project.apply_change`](core.md#project) |
| `AddCondition` | study, kind, region, value, axes, name, step, always, over_time, own | yes | `matrix study condition STUDY KIND REGION --value VALUE` | `study.add_condition(kind, region, value)` | Load or boundary condition | [`project.apply_change`](core.md#project) |
| `AddContact` | study, a, b, kind, friction, name, step, always, own | yes | `matrix study contact STUDY A B --kind tied` | `study.add_contact(a, b, kind)` | Contact | [`project.apply_change`](core.md#project) |
| `AddPart` | study, part, material, mesh, rigid | yes | `matrix study part STUDY PART` | `study.add_part(part)` | studies/lift.yaml | [`project.apply_change`](core.md#project) |
| `AddStep` | study, name, end_time, steps, dynamic | yes | `matrix study step STUDY NAME --end-time TIME` | `study.add_step(name)` | studies/lift.yaml | [`project.apply_change`](core.md#project) |
| `SetCurve` | study, name, points, shape | yes | `matrix study curve STUDY NAME POINTS` | `study.set_curve(name, points)` | studies/lift.yaml | [`project.apply_change`](core.md#project) |
| `FindContacts` | gap, among | yes | `matrix physics contact --find 1mm` | `study.find_contacts(gap)` | Find contacts | [`parts.find_contacts`](geometry.md#parts), [`project.apply_change`](core.md#project) |
| `SetMaterial` | region, material | yes | `matrix material set PART NAME` | `part.material = name` | Material library, Light | [`materials.find_material`](core.md#materials) |
| `EditMaterial` | material, values | yes, a new version | `matrix material edit NAME` | `mx.Material(...)` | Material editor | [`validation.check_material`](core.md#validation), [`materials.save_material`](core.md#materials), [`study.test_material`](engine.md#study) |
| `WriteEquation` | text, unknowns, conditions | yes | `matrix physics equation FILE` | `study.add_equation(...)` | Equation editor | [`equations.parse_equation`](analysis.md#equations), [`equations.check_equation`](analysis.md#equations), [`equations.make_exact_test`](analysis.md#equations) |
| `SetSolverOption` | tool, name, value | yes | `matrix tool set TOOL NAME=VALUE` | `mx.tools.TOOL.options[name] = value` | FEBio, Kratos, MOOSE, Project Chrono, FEniCSx, PETSc, MFEM, SUNDIALS, OpenFOAM, PFFDTD, Pyroomacoustics, Mitsuba 3, TouchSim, PyMC | [`contract.set_option`](adapters.md#contract) |

## Devices and nerves

| Command | Inputs | Way back | Command line | Python | Windows | Functions |
|---|---|---|---|---|---|---|
| `AddSensor` | kind, region, density | yes | `matrix device add KIND REGION` | `part.add_sensor(...)` | Sensor, Nerve input | [`sensors.place_sensors`](devices.md#sensors), [`touchsim.make_fibres`](adapters.md#touchsim) |
| `AddMuscleCommand` | muscle, source | yes | `matrix device muscle biceps` | `muscle.command = ...` | Nerve output | [`nerves.motor_pool`](devices.md#nerves), [`actuators.activate`](devices.md#actuators) |
| `SetRule` | file or function | yes | `matrix device rule FILE` | `world.set_rule(rule)` | Computation and commands | [`rule.load_rule`](devices.md#rule) |
| `EditCircuit` | device, parts, wires | yes | `matrix device circuit FILE` | `device.circuit = ...` | Circuit editor | [`circuits.build_equations`](devices.md#circuits), [`circuits.solve_circuit`](devices.md#circuits) |
| `EditLens` | camera, lens | yes | `matrix device lens FILE` | `camera.lens = ...` | Camera and lens | [`optiland.lens_data`](adapters.md#optiland), [`optiland.improve_lens`](adapters.md#optiland) |

## Studies and runs

| Command | Inputs | Way back | Command line | Python | Windows | Functions |
|---|---|---|---|---|---|---|
| `NewStudy` | name, part, kind, mesh | yes | `matrix study new NAME` | `project.add_study(name)` | studies/lift.yaml, Coupling | [`study.make_plan`](engine.md#study), [`coupling.group_coupled`](engine.md#coupling) |
| `ChooseOutputs` | study, values, every_steps, every, at, own | yes | `matrix study outputs STUDY --values movement,stress --every 0.1s` | `study.choose_outputs(values)` | Results to store | [`study.list_outputs`](engine.md#study), [`project.apply_change`](core.md#project) |
| `CheckStudy` | study | not needed | `matrix check STUDY` | `study.check()` | Check before running | [`preflight.check_all`](engine.md#preflight), [`preflight.estimate`](engine.md#preflight) |
| `RunStudy` | study, cores, allow_holes, wait, mesh, folder | delete run | `matrix run STUDY` | `study.run()` | Run monitor | [`study.run_study`](engine.md#study), [`jobs.start_plan`](engine.md#jobs), [`coupling.run_coupled`](engine.md#coupling) |
| `Sweep` | study, ranges | delete runs | `matrix sweep STUDY ...` | `study.sweep(...)` | Parameter sweep | [`study.sweep`](engine.md#study) |
| `StopRun, ResumeRun` | run | not needed | `matrix stop, matrix continue` | `run.stop(), run.resume()` | Run monitor, Job details | [`jobs.stop`](engine.md#jobs), [`jobs.resume`](engine.md#jobs) |
| `ListRuns` | none | not needed | `matrix status` | `project.runs()` | Jobs and clusters | [`jobs.watch`](engine.md#jobs) |
| `WatchRun` | run | not needed | `matrix status, matrix watch, matrix logs` | `run.watch()` | Run monitor, Jobs and clusters | [`jobs.watch`](engine.md#jobs), [`failures.explain`](engine.md#failures) |
| `FollowValues` | run, values, limits | not needed | `matrix watch RUN --value force` | `run.live(...)` | Live values | [`service.watch_values`](engine.md#service), [`jobs.live_values`](engine.md#jobs) |
| `StepWorld` | time or condition | go back to a saved moment | `matrix world walk --step 0.04` | `world.step(dt)` | Main window | [`world.step_world`](engine.md#world), [`world.run_until`](engine.md#world) |
| `BranchWorld` | time | delete branch | `matrix world walk --from 1.2s` | `world.branch(time)` | Main window | [`world.branch_from`](engine.md#world) |

## Results, sound, and pictures

| Command | Inputs | Way back | Command line | Python | Windows | Functions |
|---|---|---|---|---|---|---|
| `ReadResult` | run, field, part, place, number, target, yes | not needed | `matrix results STUDY` | `run.field(name)` | Add filter | [`reader.read_field`](results.md#reader), [`reader.value_at`](results.md#reader), [`paraview.call`](adapters.md#paraview) |
| `FindValues` | run, field, part, above, below, largest | not needed | `matrix results RUN --find stress --largest 10` | `run.find(name, ...)` | Find by value | [`reader.find_values`](results.md#reader), [`selection.select_by_result`](geometry.md#selection) |
| `SaveView` | name | yes | `matrix views save NAME` | `project.views[name]` | Saved views | [`view_tools.save_view`](desktop.md#view-tools), [`view_tools.go_to_view`](desktop.md#view-tools), [`view_tools.link_views`](desktop.md#view-tools), [`view_tools.open_window`](desktop.md#view-tools), [`view_tools.take_apart`](desktop.md#view-tools) |
| `SavePicture` | run, target, field, part, view, size, background, colours, smallest, largest, moved, time, state, display, camera, yes | delete file | `matrix results RUN --picture FILE` | `run.picture(view, path)` | Save picture | [`view3d.save_picture`](desktop.md#view3d), [`plots.export_table`](desktop.md#plots) |
| `Plot` | run, field, part, from, to, count, target, yes | not needed | `matrix plot STUDY --value force` | `run.plot(...)` | Plot | [`plots.plot`](desktop.md#plots) |
| `CheckResult` | run | not needed | `matrix results STUDY --checks` | `run.checks()` | Result checks | [`balance.force_balance`](results.md#balance), [`balance.energy_balance`](results.md#balance), [`balance.mass_balance`](results.md#balance) |
| `CompareRuns` | run, other | not needed | `matrix compare RUN DATA` | `run.compare(data)` | Compare runs | [`compare.compare_run`](analysis.md#compare), [`compare.compare_runs`](analysis.md#compare) |
| `FitParameters` | study, parameters, data | delete runs | `matrix fit STUDY` | `study.fit(...)` | Fit to measurement | [`fit.screen`](analysis.md#fit), [`fit.fit`](analysis.md#fit), [`fit.judge`](analysis.md#fit) |
| `HearSound` | run, ear | not needed | `matrix render STUDY --sound` | `run.sound(ear)` | Sound at the ears | [`pyroom.join_low_and_high`](adapters.md#pyroom), [`sensors.ear_signal`](devices.md#sensors), [`plots.play_sound`](desktop.md#plots) |
| `NewCamera` | name, view | yes | `matrix camera new NAME` | `project.add_camera(name)` | Mitsuba: scene.xml | [`mitsuba.convert_scene`](adapters.md#mitsuba) |
| `AddLight` | camera, kind, strength, place, look_at, from, colour, size, file | yes | `matrix camera light KIND` | `camera.add_light(kind)` | Mitsuba: scene.xml | [`mitsuba.convert_scene`](adapters.md#mitsuba) |
| `CheckCamera` | camera | not needed | `matrix camera check --camera front` | `camera.check()` | Mitsuba: scene.xml | [`mitsuba.convert_scene`](adapters.md#mitsuba) |
| `ListLooks` | none | not needed | `matrix camera looks` | `mx.looks()` | Mitsuba: scene.xml | [`mitsuba.convert_scene`](adapters.md#mitsuba) |
| `RenderImage` | run, camera, time, rays, cores | delete file | `matrix render --camera front, matrix render STUDY --camera front` | `camera.render(), run.render(camera)` | Mitsuba: scene.xml | [`mitsuba.convert_scene`](adapters.md#mitsuba), [`mitsuba.render`](adapters.md#mitsuba) |
| `RenderAnimation` | run, camera, range | delete files | `matrix render STUDY --film` | `run.film(camera)` | Render animation | [`mitsuba.render_film`](adapters.md#mitsuba) |
| `ComparePhotograph` | picture, photograph | not needed | `matrix realism PICTURE PHOTO` | `mx.realism(a, b)` | Compare with a photograph | [`compare.compare_picture`](analysis.md#compare) |
| `MakeReport` | runs, parts | delete file | `matrix report STUDY` | `run.report()` | Report | [`report.make_report`](analysis.md#report) |

## Tools, clusters, and plugins

| Command | Inputs | Way back | Command line | Python | Windows | Functions |
|---|---|---|---|---|---|---|
| `InstallTool, RemoveTool` | tool | install again | `matrix install TOOL, matrix remove TOOL` | `mx.tools.install(name)` | Tool manager, Installing | [`registry.install`](manager.md#registry), [`registry.remove`](manager.md#registry) |
| `UpdateTool` | tool | earlier version is kept | `matrix update TOOL` | `mx.tools.update(name)` | Tool manager, Updates | [`registry.update`](manager.md#registry) |
| `LinkTool` | tool, path | yes | `matrix tool link TOOL PATH` | `mx.tools.link(name, path)` | Tool manager | [`registry.link_own`](manager.md#registry) |
| `ListTools` | none | not needed | `matrix tool list` | `mx.tools.list()` | Tool manager | [`registry.list_tools`](manager.md#registry) |
| `DescribeTool` | tool, feature, kind, label, from, count | not needed | `matrix tool describe TOOL` | `mx.tools.TOOL.describe(name)` | Tool manager | [`catalogue.list_features`](adapters.md#catalogue) |
| `SearchTools` | words, tool, kind, label, from, count | not needed | `matrix tool search WORDS` | `mx.tools.TOOL.search(words)` | Tool manager | [`catalogue.list_features`](adapters.md#catalogue) |
| `GetOption` | tool, name | not needed | `matrix tool get TOOL NAME` | `mx.tools.TOOL.options[name]` | Tool manager | [`contract.get_option`](adapters.md#contract) |
| `RunTool` | tool, arguments, folder | delete the new files | `matrix exec TOOL -- ARGUMENTS` | `mx.tools.TOOL.run(...)` | Tool manager | [`process.start_process`](engine.md#process) |
| `CallTool` | tool, function, values, source, target, yes | depends on the function, said beforehand | `matrix tool call TOOL FUNCTION` | `mx.tools.TOOL.call(...)` | Tool functions: Gmsh, Tool functions: Mitsuba 3 | [`contract.call`](adapters.md#contract) |
| `OpenTool` | tool, file | changes are listed first | `matrix tool open TOOL` | `mx.tools.TOOL.open()` | Tool functions: Gmsh, Tool functions: Mitsuba 3 | [`contract.open_window`](adapters.md#contract), [`blender.return_scene`](adapters.md#blender) |
| `AddCluster, TestCluster` | name, host, limits | yes | `matrix cluster add NAME` | `mx.clusters.add(...)` | Cluster settings, lab-cluster.yaml | [`slurm.test_cluster`](engine.md#slurm) |
| `FetchResults` | run, what | delete copy | `matrix fetch RUN` | `run.fetch()` | Jobs and clusters, Job details | [`slurm.fetch`](engine.md#slurm) |
| `ShowInputFiles` | step | not needed | `matrix run STUDY --write-only` | `step.files()` | Job script, Slurm, preCICE: config.xml, PETSc options, PFFDTD: room.json | [`contract.render_input`](adapters.md#contract), [`slurm.make_script`](engine.md#slurm), [`coupling.make_precice_config`](engine.md#coupling) |
| `AddPlugin` | file or name | remove | `matrix plugin add FILE` | `mx.plugins.add(path)` | Plugins | [`plugins.load_plugin`](manager.md#plugins), [`plugins.make_plugin`](manager.md#plugins) |
| `RunMacro` | name | as its commands say | `matrix python macros/NAME.py` | `mx.run_script(path)` | Macros | [`macros.record`](desktop.md#macros), [`macros.run_macro`](desktop.md#macros), [`macros.add_button`](desktop.md#macros) |
| `FindFaultyPlugin` | answer each round | turns all on again | `matrix --no-plugins` | `mx.plugins.find_faulty()` | Find a faulty plugin | [`app.start_without_plugins`](desktop.md#app), [`plugins.find_faulty`](manager.md#plugins) |
| `TurnOffPlugin` | name | yes | `matrix plugin off NAME` | `mx.plugins[name].off()` | Plugins | [`plugins.turn_off`](manager.md#plugins) |
| `ConvertUnit` | value, unit | not needed | `matrix unit 30N/cm2 MPa` | `mx.Q("30 N/cm²").to("MPa")` | Unit converter | [`units.parse_quantity`](core.md#units), [`units.convert`](core.md#units) |
| `UserSettings` | name, value, reset, search, changed, export, import | yes | `matrix settings list, get, set, reset, export, import` | `mx.settings.export(path)` | Appearance | [`layout.search_settings`](desktop.md#layout), [`settings.changed_settings`](core.md#settings), [`settings.reset_setting`](core.md#settings), [`settings.export_settings`](core.md#settings), [`settings.import_settings`](core.md#settings) |
| `TestNetwork` | none | not needed | `matrix doctor --network` | `mx.doctor(network=True)` | Network | [`network.test_connection`](manager.md#network) |
| `CheckComputer` | none | not needed | `matrix doctor` | `mx.doctor()` | System check | [`registry.check_computer`](manager.md#registry) |
