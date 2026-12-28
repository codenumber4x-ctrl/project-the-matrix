<!-- Written by build_modules.py from source/. Change the source, not this page. -->

# Windows and their functions

All 149 windows of the [mockup](../interfaces/mockup-map.md), and what runs behind each.

| Window | Command | Functions |
|---|---|---|
| Start screen | OpenProject | [`app.open_project_window`](desktop.md#app), [`project.open_project`](core.md#project) |
| While starting | OpenProject | [`app.open_project_window`](desktop.md#app), [`project.open_project`](core.md#project) |
| First start | NewProject | [`project.create_project`](core.md#project) |
| New project | NewProject | [`project.create_project`](core.md#project) |
| Open project | OpenProject | [`app.open_project_window`](desktop.md#app), [`project.open_project`](core.md#project) |
| Do you trust this project? | TrustProject | [`trust.trust_project`](core.md#trust) |
| Project files | ShowInfo | [`project.list_items`](core.md#project) |
| Import report | ImportFile | [`importers.import_file`](geometry.md#importers), [`importers.report_import`](geometry.md#importers), [`repair.find_problems`](geometry.md#repair) |
| Import | MeshFile, ViewFile, ImportFile, ImportMesh | [`single_file.mesh_file`](geometry.md#single-file), [`file_api.show`](python.md#file-api), [`importers.import_file`](geometry.md#importers), [`importers.report_import`](geometry.md#importers), [`repair.find_problems`](geometry.md#repair), [`mesh_input.read_mesh`](geometry.md#mesh-input) |
| Work on one file | MeshFile, RepairFile, ConvertFile, CheckFile, SolveFile, ViewFile | [`single_file.mesh_file`](geometry.md#single-file), [`single_file.repair_file`](geometry.md#single-file), [`single_file.convert_file`](geometry.md#single-file), [`single_file.check_file`](geometry.md#single-file), [`file_api.solve`](python.md#file-api), [`file_api.show`](python.md#file-api) |
| Export | ConvertFile, ExportItem | [`single_file.convert_file`](geometry.md#single-file), [`exporters.export_file`](geometry.md#exporters), [`exporters.export_scene`](geometry.md#exporters), [`exporters.export_mesh`](geometry.md#exporters), [`exporters.export_results`](geometry.md#exporters), [`exporters.export_solver_case`](geometry.md#exporters) |
| Package project | PackageProject | [`report.make_package`](analysis.md#report), [`report.test_package`](analysis.md#report) |
| Unsaved work found | OpenProject | [`app.open_project_window`](desktop.md#app), [`project.open_project`](core.md#project) |
| History | Undo, Redo, ShowHistory | [`commands.undo`](core.md#commands), [`commands.redo`](core.md#commands), [`history.as_python`](core.md#history), [`history.compare`](core.md#history) |
| Examples | OpenExample | [`project.create_project`](core.md#project) |
| Refresh from file | RefreshFile | [`importers.refresh_file`](geometry.md#importers), [`importers.match_regions`](geometry.md#importers) |
| Find missing files | FindMissingFiles | [`files.find_missing`](core.md#files), [`files.find_again`](core.md#files) |
| Take from another project | TakeItems | [`project.take_from`](core.md#project) |
| Project settings | SetProjectSettings | [`project.apply_change`](core.md#project), [`registry.compare_lock`](manager.md#registry), [`trust.trust_project`](core.md#trust) |
| Comments and labels | AddComment | [`project.add_comment`](core.md#project), [`view3d.show_label`](desktop.md#view3d) |
| Save picture | SavePicture | [`view3d.save_picture`](desktop.md#view3d), [`plots.export_table`](desktop.md#plots) |
| Add part | AddShape, CombineShapes, MakeAirSpace | [`parts.make_shape`](geometry.md#parts), [`parts.combine`](geometry.md#parts), [`parts.make_fluid_space`](geometry.md#parts) |
| Joint | AddJoint | [`parts.add_joint`](geometry.md#parts) |
| Import environment | ImportEnvironment | [`importers.read_scene`](geometry.md#importers), [`environment.find_gaps`](geometry.md#environment), [`environment.suggest_material`](geometry.md#environment) |
| Environment | ImportEnvironment, SetAir | [`importers.read_scene`](geometry.md#importers), [`environment.find_gaps`](geometry.md#environment), [`environment.suggest_material`](geometry.md#environment), [`project.apply_change`](core.md#project) |
| Starter library | AddLibraryItem | [`starter.search`](manager.md#starter), [`starter.place_item`](manager.md#starter), [`starter.check_card`](manager.md#starter) |
| Repair geometry | RepairFile, RepairGeometry | [`single_file.repair_file`](geometry.md#single-file), [`repair.repair_shape`](geometry.md#repair), [`repair.measure_change`](geometry.md#repair) |
| Meshers | MeshFile, GenerateMesh, MeshAgain | [`single_file.mesh_file`](geometry.md#single-file), [`meshing.make_mesh`](geometry.md#meshing), [`meshing.check_quality`](geometry.md#meshing), [`mesh_input.surface_of`](geometry.md#mesh-input) |
| Fibre directions | MakeFibres | [`fibres.make_fibres`](geometry.md#fibres), [`fibres.measure_fibres`](geometry.md#fibres) |
| Mesh quality | CheckFile, GenerateMesh | [`single_file.check_file`](geometry.md#single-file), [`meshing.make_mesh`](geometry.md#meshing), [`meshing.check_quality`](geometry.md#meshing) |
| Refinement study | MeshConvergence | [`study.refine_study`](engine.md#study), [`balance.estimate_error`](results.md#balance) |
| Select by rule | NameRegion, MeasureRegion | [`selection.select_by_rule`](geometry.md#selection), [`selection.grow`](geometry.md#selection), [`parts.name_region`](geometry.md#parts), [`importers.match_regions`](geometry.md#importers) |
| Move and rotate | MoveItem | [`view_tools.show_handles`](desktop.md#view-tools), [`scene.place`](core.md#scene), [`scene.snap`](core.md#scene) |
| Local axes | AddAxes | [`parts.make_axes`](geometry.md#parts) |
| Add physics | AddPhysics | [`catalogue.list_features`](adapters.md#catalogue), [`project.apply_change`](core.md#project) |
| Load or boundary condition | NameRegion, AddCondition | [`selection.select_by_rule`](geometry.md#selection), [`selection.grow`](geometry.md#selection), [`parts.name_region`](geometry.md#parts), [`project.apply_change`](core.md#project) |
| Contact | AddContact | [`project.apply_change`](core.md#project) |
| Material editor | EditMaterial | [`validation.check_material`](core.md#validation), [`materials.save_material`](core.md#materials), [`study.test_material`](engine.md#study) |
| Material library | SetMaterial | [`materials.find_material`](core.md#materials) |
| Equation editor | WriteEquation | [`equations.parse_equation`](analysis.md#equations), [`equations.check_equation`](analysis.md#equations), [`equations.make_exact_test`](analysis.md#equations) |
| Parameters | SetParameter | [`parameters.set_parameter`](core.md#parameters), [`parameters.where_used`](core.md#parameters), [`parameters.load_table`](core.md#parameters) |
| Find contacts | FindContacts | [`parts.find_contacts`](geometry.md#parts), [`project.apply_change`](core.md#project) |
| Nerve input | AddSensor | [`sensors.place_sensors`](devices.md#sensors), [`touchsim.make_fibres`](adapters.md#touchsim) |
| Computation and commands | SetRule | [`rule.load_rule`](devices.md#rule) |
| Nerve output | AddMuscleCommand | [`nerves.motor_pool`](devices.md#nerves), [`actuators.activate`](devices.md#actuators) |
| Sensor | AddSensor | [`sensors.place_sensors`](devices.md#sensors), [`touchsim.make_fibres`](adapters.md#touchsim) |
| Circuit editor | EditCircuit | [`circuits.build_equations`](devices.md#circuits), [`circuits.solve_circuit`](devices.md#circuits) |
| FEBio | SetSolverOption | [`contract.set_option`](adapters.md#contract) |
| Kratos | SetSolverOption | [`contract.set_option`](adapters.md#contract) |
| MOOSE | SetSolverOption | [`contract.set_option`](adapters.md#contract) |
| Project Chrono | SetSolverOption | [`contract.set_option`](adapters.md#contract) |
| FEniCSx, PETSc | SetSolverOption | [`contract.set_option`](adapters.md#contract) |
| MFEM | SetSolverOption | [`contract.set_option`](adapters.md#contract) |
| SUNDIALS | SetSolverOption | [`contract.set_option`](adapters.md#contract) |
| OpenFOAM | SetSolverOption | [`contract.set_option`](adapters.md#contract) |
| PFFDTD | SetSolverOption | [`contract.set_option`](adapters.md#contract) |
| Pyroomacoustics | SetSolverOption | [`contract.set_option`](adapters.md#contract) |
| Mitsuba 3 | SetSolverOption | [`contract.set_option`](adapters.md#contract) |
| TouchSim | SetSolverOption | [`contract.set_option`](adapters.md#contract) |
| PyMC | SetSolverOption | [`contract.set_option`](adapters.md#contract) |
| Check before running | CheckStudy | [`preflight.check_all`](engine.md#preflight), [`preflight.estimate`](engine.md#preflight) |
| Coupling | NewStudy | [`study.make_plan`](engine.md#study), [`coupling.group_coupled`](engine.md#coupling) |
| Parameter sweep | Sweep | [`study.sweep`](engine.md#study) |
| Run monitor | RunStudy, StopRun, ResumeRun, WatchRun | [`study.run_study`](engine.md#study), [`jobs.start_plan`](engine.md#jobs), [`coupling.run_coupled`](engine.md#coupling), [`jobs.stop`](engine.md#jobs), [`jobs.resume`](engine.md#jobs), [`jobs.watch`](engine.md#jobs), [`failures.explain`](engine.md#failures) |
| Jobs and clusters | ListRuns, WatchRun, FetchResults | [`jobs.watch`](engine.md#jobs), [`failures.explain`](engine.md#failures), [`slurm.fetch`](engine.md#slurm) |
| Cluster settings | AddCluster, TestCluster | [`slurm.test_cluster`](engine.md#slurm) |
| Job details | StopRun, ResumeRun, FetchResults | [`jobs.stop`](engine.md#jobs), [`jobs.resume`](engine.md#jobs), [`slurm.fetch`](engine.md#slurm) |
| Results to store | ChooseOutputs | [`study.list_outputs`](engine.md#study), [`project.apply_change`](core.md#project) |
| Live values | FollowValues | [`service.watch_values`](engine.md#service), [`jobs.live_values`](engine.md#jobs) |
| Notifications | none, it only shows or changes the user's own settings | [`notices.show_notice`](desktop.md#notices), [`notices.open_notice`](desktop.md#notices) |
| project.yaml | SetValue | [`commands.execute`](core.md#commands), [`project.apply_change`](core.md#project) |
| studies/lift.yaml | SetValue, AddPart, AddStep, SetCurve, NewStudy | [`commands.execute`](core.md#commands), [`project.apply_change`](core.md#project), [`study.make_plan`](engine.md#study), [`coupling.group_coupled`](engine.md#coupling) |
| materials/muscle.yaml | SetValue | [`commands.execute`](core.md#commands), [`project.apply_change`](core.md#project) |
| lab-cluster.yaml | AddCluster, TestCluster | [`slurm.test_cluster`](engine.md#slurm) |
| Job script, Slurm | ShowInputFiles | [`contract.render_input`](adapters.md#contract), [`slurm.make_script`](engine.md#slurm), [`coupling.make_precice_config`](engine.md#coupling) |
| FEBio: lift.feb | SolveFile | [`file_api.solve`](python.md#file-api) |
| OpenFOAM: controlDict | SolveFile | [`file_api.solve`](python.md#file-api) |
| preCICE: config.xml | ShowInputFiles | [`contract.render_input`](adapters.md#contract), [`slurm.make_script`](engine.md#slurm), [`coupling.make_precice_config`](engine.md#coupling) |
| Kratos: parameters | SolveFile | [`file_api.solve`](python.md#file-api) |
| MOOSE: input.i | SolveFile | [`file_api.solve`](python.md#file-api) |
| PETSc options | ShowInputFiles | [`contract.render_input`](adapters.md#contract), [`slurm.make_script`](engine.md#slurm), [`coupling.make_precice_config`](engine.md#coupling) |
| PFFDTD: room.json | ShowInputFiles | [`contract.render_input`](adapters.md#contract), [`slurm.make_script`](engine.md#slurm), [`coupling.make_precice_config`](engine.md#coupling) |
| Mitsuba: scene.xml | NewCamera, AddLight, CheckCamera, ListLooks, RenderImage | [`mitsuba.convert_scene`](adapters.md#mitsuba), [`mitsuba.render`](adapters.md#mitsuba) |
| The file could not be read completely | none, it opens on error E-READ | [`problems.show_error`](desktop.md#problems) |
| The mesh cannot be used | none, it opens on error E-SHAPE, none, it opens on error E-MESH | [`problems.show_error`](desktop.md#problems) |
| The solver stopped at 0.22 s | none, it opens on error E-CONVERGE | [`problems.show_error`](desktop.md#problems) |
| Two solvers do not agree | none, it opens on error E-COUPLE | [`problems.show_error`](desktop.md#problems) |
| FEBio ended without a message | none, it opens on error E-WORKER, none, it opens on error E-TOOL, none, it opens on error E-ENGINE | [`problems.show_error`](desktop.md#problems) |
| This study is too large for this computer | none, it opens on error E-MEMORY | [`problems.show_error`](desktop.md#problems) |
| The disk is almost full | none, it opens on error E-DISK | [`problems.show_error`](desktop.md#problems) |
| No suitable graphics card | none, it opens on error E-GPU | [`problems.show_error`](desktop.md#problems) |
| The cluster does not answer | none, it opens on error E-SSH | [`problems.show_error`](desktop.md#problems) |
| The cluster refused the job | none, it opens on error E-SLURM | [`problems.show_error`](desktop.md#problems) |
| Two tools do not fit together | none, it opens on error E-VERSION | [`problems.show_error`](desktop.md#problems) |
| A settings file has a mistake | none, it opens on error E-CONFIG, none, it opens on error E-INPUT, none, it opens on error E-UNIT, none, it opens on error E-NOTFOUND | [`problems.show_error`](desktop.md#problems) |
| A plugin stopped working | none, it opens on error E-RULE, none, it opens on error E-PLUGIN | [`problems.show_error`](desktop.md#problems) |
| The equation cannot be solved yet | none, it opens on error E-CIRCUIT, none, it opens on error E-EQUATION | [`problems.show_error`](desktop.md#problems) |
| The data cannot decide this value | none, it opens on error E-FIT | [`problems.show_error`](desktop.md#problems) |
| The result file is not complete | none, it opens on error E-FORMAT, none, it opens on error E-LOCKED, none, it opens on error E-EXPORT, none, it opens on error E-CHECKPOINT, none, it opens on error E-RESULT | [`problems.show_error`](desktop.md#problems) |
| A material could not be converted | none, it opens on error E-RENDER | [`problems.show_error`](desktop.md#problems) |
| Mitsuba cannot start its fast mode | none, it opens on error E-LLVM | [`problems.show_error`](desktop.md#problems) |
| The tool was not installed | none, it opens on error E-MISSING, none, it opens on error E-INSTALL | [`problems.show_error`](desktop.md#problems) |
| No connection for the download | none, it opens on error E-NET | [`problems.show_error`](desktop.md#problems) |
| Add filter | ReadResult | [`reader.read_field`](results.md#reader), [`reader.value_at`](results.md#reader), [`paraview.call`](adapters.md#paraview) |
| Plot | Plot | [`plots.plot`](desktop.md#plots) |
| Compare runs | CompareRuns | [`compare.compare_run`](analysis.md#compare), [`compare.compare_runs`](analysis.md#compare) |
| Result checks | CheckResult | [`balance.force_balance`](results.md#balance), [`balance.energy_balance`](results.md#balance), [`balance.mass_balance`](results.md#balance) |
| Fit to measurement | FitParameters | [`fit.screen`](analysis.md#fit), [`fit.fit`](analysis.md#fit), [`fit.judge`](analysis.md#fit) |
| Report | MakeReport | [`report.make_report`](analysis.md#report) |
| Sound at the ears | HearSound | [`pyroom.join_low_and_high`](adapters.md#pyroom), [`sensors.ear_signal`](devices.md#sensors), [`plots.play_sound`](desktop.md#plots) |
| Camera and lens | EditLens | [`optiland.lens_data`](adapters.md#optiland), [`optiland.improve_lens`](adapters.md#optiland) |
| Light | SetMaterial | [`materials.find_material`](core.md#materials) |
| Render animation | RenderAnimation | [`mitsuba.render_film`](adapters.md#mitsuba) |
| Compare with a photograph | ComparePhotograph | [`compare.compare_picture`](analysis.md#compare) |
| Find by value | FindValues | [`reader.find_values`](results.md#reader), [`selection.select_by_result`](geometry.md#selection) |
| Saved views | SaveView | [`view_tools.save_view`](desktop.md#view-tools), [`view_tools.go_to_view`](desktop.md#view-tools), [`view_tools.link_views`](desktop.md#view-tools), [`view_tools.open_window`](desktop.md#view-tools), [`view_tools.take_apart`](desktop.md#view-tools) |
| Tool functions: Gmsh | CallTool, OpenTool | [`contract.call`](adapters.md#contract), [`contract.open_window`](adapters.md#contract), [`blender.return_scene`](adapters.md#blender) |
| Tool functions: Mitsuba 3 | CallTool, OpenTool | [`contract.call`](adapters.md#contract), [`contract.open_window`](adapters.md#contract), [`blender.return_scene`](adapters.md#blender) |
| Tool manager | InstallTool, RemoveTool, UpdateTool, LinkTool, ListTools, DescribeTool, SearchTools, GetOption, RunTool | [`registry.install`](manager.md#registry), [`registry.remove`](manager.md#registry), [`registry.update`](manager.md#registry), [`registry.link_own`](manager.md#registry), [`registry.list_tools`](manager.md#registry), [`catalogue.list_features`](adapters.md#catalogue), [`contract.get_option`](adapters.md#contract), [`process.start_process`](engine.md#process) |
| Installing | InstallTool, RemoveTool | [`registry.install`](manager.md#registry), [`registry.remove`](manager.md#registry) |
| Plugins | AddPlugin, TurnOffPlugin | [`plugins.load_plugin`](manager.md#plugins), [`plugins.make_plugin`](manager.md#plugins), [`plugins.turn_off`](manager.md#plugins) |
| Macros | RunMacro | [`macros.record`](desktop.md#macros), [`macros.run_macro`](desktop.md#macros), [`macros.add_button`](desktop.md#macros) |
| Find a faulty plugin | FindFaultyPlugin | [`app.start_without_plugins`](desktop.md#app), [`plugins.find_faulty`](manager.md#plugins) |
| Unit converter | ConvertUnit | [`units.parse_quantity`](core.md#units), [`units.convert`](core.md#units) |
| Appearance | UserSettings, none, it only shows or changes the user's own settings | [`layout.search_settings`](desktop.md#layout), [`settings.changed_settings`](core.md#settings), [`settings.reset_setting`](core.md#settings), [`settings.export_settings`](core.md#settings), [`settings.import_settings`](core.md#settings), [`layout.set_theme`](desktop.md#layout), [`settings.write_setting`](core.md#settings) |
| Files and saving | SaveProject | [`project.save_project`](core.md#project) |
| Units | none, it only shows or changes the user's own settings | [`layout.set_theme`](desktop.md#layout), [`settings.write_setting`](core.md#settings) |
| Computing | none, it only shows or changes the user's own settings | [`settings.write_setting`](core.md#settings) |
| 3D view and mouse | none, it only shows or changes the user's own settings | [`layout.set_theme`](desktop.md#layout), [`settings.write_setting`](core.md#settings) |
| Keyboard | none, it only shows or changes the user's own settings | [`layout.bind_key`](desktop.md#layout) |
| Accessibility | none, it only shows or changes the user's own settings | [`layout.set_theme`](desktop.md#layout), [`settings.write_setting`](core.md#settings) |
| Privacy and safety | none, it only shows or changes the user's own settings | [`settings.write_setting`](core.md#settings) |
| Updates | UpdateTool, none, it only shows or changes the user's own settings | [`registry.update`](manager.md#registry), [`settings.write_setting`](core.md#settings) |
| Mesh and physics | none, it only shows or changes the user's own settings | [`settings.write_setting`](core.md#settings) |
| Results and reports | none, it only shows or changes the user's own settings | [`settings.write_setting`](core.md#settings) |
| Sound output | none, it only shows or changes the user's own settings | [`settings.write_setting`](core.md#settings) |
| Notifications | none, it only shows or changes the user's own settings | [`settings.write_setting`](core.md#settings) |
| Network | TestNetwork | [`network.test_connection`](manager.md#network) |
| Other programs | none, it only shows or changes the user's own settings | [`settings.write_setting`](core.md#settings) |
| Logs | none, it only shows or changes the user's own settings | [`logs.collect`](core.md#logs), [`logs.clean_logs`](core.md#logs) |
| Guides | none, it only shows or changes the user's own settings | [`forms.explain_setting`](desktop.md#forms) |
| Reference | none, it only shows or changes the user's own settings | [`forms.explain_setting`](desktop.md#forms) |
| Quick keys | none, it only shows or changes the user's own settings | [`layout.bind_key`](desktop.md#layout) |
| System check | CheckComputer | [`registry.check_computer`](manager.md#registry) |
| Command line | none, it only shows or changes the user's own settings | [`forms.explain_setting`](desktop.md#forms) |
| Report a problem | none, it only shows or changes the user's own settings | [`problems.make_problem_report`](desktop.md#problems) |
| Licences | none, it only shows or changes the user's own settings | [`registry.list_tools`](manager.md#registry) |
| About | none, it only shows or changes the user's own settings | [`registry.list_tools`](manager.md#registry) |
| What's new | none, it only shows or changes the user's own settings | [`layout.show_news`](desktop.md#layout) |
