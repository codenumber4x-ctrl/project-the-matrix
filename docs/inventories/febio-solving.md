# FEBio solving, mesh changes, and outputs

This page is produced from FEBio 4.13 itself, by asking it for every registered feature. Do not edit it by
hand. Units are FEBio's own symbols: `M` mass, `L` length, `t` time, `T` temperature, `P` pressure, `F` force,
`n` amount, `d` degrees, `r` radians. "Default not set" means FEBio leaves the value undefined, so our adapter must
always write it. "Holds" lists other features that go inside this one.

## Kinds of analysis and tasks

23 features.

| Name in file | Module | Settings | Holds |
|---|---|---|---|
| `biphasic` | biphasic | `analysis` (default 0); `time_steps` (default 10); `step_size` (t, default 0.1, ≥ 0); `final_time` (default 0, ≥ 0); `plot_zero_state` (default false); `plot_range`; `plot_level` (default 1); `output_level` (default 1); `plot_stride` (default 1); `output_stride` (default 1); `adaptor_re_solve` (default true) | `time_stepper` (optional), `solver` |
| `diagnose` | core | None |  |
| `jfnk tangent test` | core | None |  |
| `optimize` | core | None |  |
| `param_run` | core | None |  |
| `parameter_sweep` | core | None | `param` (optional) |
| `quick_restart_test` | core | None |  |
| `rci_solve` | core | None |  |
| `reset_test` | core | None |  |
| `restart` | core | None |  |
| `restart_test` | core | None |  |
| `solve` | core | None |  |
| `stiffness_test` | core | None |  |
| `test` | core | None |  |
| `fluid` | fluid | `analysis` (default 0); `time_steps` (default 10); `step_size` (t, default 0.1, ≥ 0); `final_time` (default 0, ≥ 0); `plot_zero_state` (default false); `plot_range`; `plot_level` (default 1); `output_level` (default 1); `plot_stride` (default 1); `output_stride` (default 1); `adaptor_re_solve` (default true) | `time_stepper` (optional), `solver` |
| `fluid-FSI` | fluid-FSI | `analysis` (default 0); `time_steps` (default 10); `step_size` (t, default 0.1, ≥ 0); `final_time` (default 0, ≥ 0); `plot_zero_state` (default false); `plot_range`; `plot_level` (default 1); `output_level` (default 1); `plot_stride` (default 1); `output_stride` (default 1); `adaptor_re_solve` (default true) | `time_stepper` (optional), `solver` |
| `fluid-solutes` | fluid-solutes | `analysis` (default 0); `time_steps` (default 10); `step_size` (t, default 0.1, ≥ 0); `final_time` (default 0, ≥ 0); `plot_zero_state` (default false); `plot_range`; `plot_level` (default 1); `output_level` (default 1); `plot_stride` (default 1); `output_stride` (default 1); `adaptor_re_solve` (default true) | `time_stepper` (optional), `solver` |
| `multiphasic` | multiphasic | `analysis` (default 0); `time_steps` (default 10); `step_size` (t, default 0.1, ≥ 0); `final_time` (default 0, ≥ 0); `plot_zero_state` (default false); `plot_range`; `plot_level` (default 1); `output_level` (default 1); `plot_stride` (default 1); `output_stride` (default 1); `adaptor_re_solve` (default true) | `time_stepper` (optional), `solver` |
| `multiphasic-FSI` | multiphasic-FSI | `analysis` (default 0); `time_steps` (default 10); `step_size` (t, default 0.1, ≥ 0); `final_time` (default 0, ≥ 0); `plot_zero_state` (default false); `plot_range`; `plot_level` (default 1); `output_level` (default 1); `plot_stride` (default 1); `output_stride` (default 1); `adaptor_re_solve` (default true) | `time_stepper` (optional), `solver` |
| `polar fluid` | polar fluid | `analysis` (default 0); `time_steps` (default 10); `step_size` (t, default 0.1, ≥ 0); `final_time` (default 0, ≥ 0); `plot_zero_state` (default false); `plot_range`; `plot_level` (default 1); `output_level` (default 1); `plot_stride` (default 1); `output_stride` (default 1); `adaptor_re_solve` (default true) | `time_stepper` (optional), `solver` |
| `solid` | solid | `analysis` (default 0); `time_steps` (default 10); `step_size` (t, default 0.1, ≥ 0); `final_time` (default 0, ≥ 0); `plot_zero_state` (default false); `plot_range`; `plot_level` (default 1); `output_level` (default 1); `plot_stride` (default 1); `output_stride` (default 1); `adaptor_re_solve` (default true) | `time_stepper` (optional), `solver` |
| `solute` | solute | `analysis` (default 0); `time_steps` (default 10); `step_size` (t, default 0.1, ≥ 0); `final_time` (default 0, ≥ 0); `plot_zero_state` (default false); `plot_range`; `plot_level` (default 1); `output_level` (default 1); `plot_stride` (default 1); `output_stride` (default 1); `adaptor_re_solve` (default true) | `time_stepper` (optional), `solver` |
| `thermo-fluid` | thermo-fluid | `analysis` (default 0); `time_steps` (default 10); `step_size` (t, default 0.1, ≥ 0); `final_time` (default 0, ≥ 0); `plot_zero_state` (default false); `plot_range`; `plot_level` (default 1); `output_level` (default 1); `plot_stride` (default 1); `output_stride` (default 1); `adaptor_re_solve` (default true) | `time_stepper` (optional), `solver` |

## Physics solvers

14 features.

| Name in file | Module | Settings | Holds |
|---|---|---|---|
| `biphasic` | biphasic | `symmetric_stiffness` (default 0); `equation_scheme` (default 0); `equation_order` (default 0); `optimize_bw` (default false); `lstol` (default 0.9, ≥ 0); `lsmin` (default 0.01, ≥ 0); `lsiter` (default 5); `ls_check_jacobians` (default false); `max_refs` (default 15); `check_zero_diagonal` (default false); `zero_diagonal_tol` (default 0); `force_partition` (default 0); `reform_each_time_step` (default true); `reform_augment` (default false); `diverge_reform` (default true); `min_residual` (default 1e-20, ≥ 0); `max_residual` (default 0, ≥ 0); `dtol` (default 0.001, ≥ 0); `etol` (default 0.01, ≥ 0); `rtol` (default 0, ≥ 0); `ptol` (default 0.01); `ctol` (default 0); `mixed_formulation` (default 0); `rhoi` (default -2); `alpha` (default 1); `beta` (default 0.25); `gamma` (default 0.5); `logSolve` (default false); `arc_length` (default 0); `arc_length_scale` (default 0) | `qn_method` (optional), `linear_solver` (optional) |
| `fluid` | fluid | `symmetric_stiffness` (default 0); `equation_scheme` (default 0); `equation_order` (default 0); `optimize_bw` (default false); `lstol` (default 0.9, ≥ 0); `lsmin` (default 0.01, ≥ 0); `lsiter` (default 5); `ls_check_jacobians` (default false); `max_refs` (default 15); `check_zero_diagonal` (default false); `zero_diagonal_tol` (default 0); `force_partition` (default 0); `reform_each_time_step` (default true); `reform_augment` (default false); `diverge_reform` (default true); `min_residual` (default 1e-20, ≥ 0); `max_residual` (default 0, ≥ 0); `vtol` (default 0.001); `ftol` (default 0.001); `rhoi` (default 0); `etol` (default 0.01, ≥ 0); `rtol` (default 0.001, ≥ 0); `predictor` (default 0); `min_volume_ratio` (default 0) | `qn_method` (optional), `linear_solver` (optional) |
| `fluid-FSI` | fluid-FSI | `symmetric_stiffness` (default 0); `equation_scheme` (default 0); `equation_order` (default 0); `optimize_bw` (default false); `lstol` (default 0.9, ≥ 0); `lsmin` (default 0.01, ≥ 0); `lsiter` (default 5); `ls_check_jacobians` (default false); `max_refs` (default 15); `check_zero_diagonal` (default false); `zero_diagonal_tol` (default 0); `force_partition` (default 0); `reform_each_time_step` (default true); `reform_augment` (default false); `diverge_reform` (default true); `min_residual` (default 1e-20, ≥ 0); `max_residual` (default 0, ≥ 0); `dtol` (default 0.001); `vtol` (default 0.001); `ftol` (default 0.001); `etol` (default 0.01, ≥ 0); `rtol` (default 0.001, ≥ 0); `rhoi` (default 0); `predictor` (default 0); `min_volume_ratio` (default 0); `order` (default 2) | `qn_method` (optional), `linear_solver` (optional) |
| `fluid-solutes` | fluid-solutes | `symmetric_stiffness` (default 0); `equation_scheme` (default 0); `equation_order` (default 0); `optimize_bw` (default false); `lstol` (default 0.9, ≥ 0); `lsmin` (default 0.01, ≥ 0); `lsiter` (default 5); `ls_check_jacobians` (default false); `max_refs` (default 15); `check_zero_diagonal` (default false); `zero_diagonal_tol` (default 0); `force_partition` (default 0); `reform_each_time_step` (default true); `reform_augment` (default false); `diverge_reform` (default true); `min_residual` (default 1e-20, ≥ 0); `max_residual` (default 0, ≥ 0); `vtol` (default 0.001); `ftol` (default 0.001); `ctol` (default 0.01); `etol` (default 0.01, ≥ 0); `rtol` (default 0.001, ≥ 0); `rhoi` (default 0); `predictor` (default 0); `min_volume_ratio` (default 0); `force_positive_concentrations` (default true); `solve_strategy` (default 0); `min_C_drop` (default 0); `min_C_rise` (default 0); `min_C_num` (default 1) | `qn_method` (optional), `linear_solver` (optional) |
| `solutes` | fluid-solutes | `symmetric_stiffness` (default 0); `equation_scheme` (default 0); `equation_order` (default 0); `optimize_bw` (default false); `lstol` (default 0.9, ≥ 0); `lsmin` (default 0.01, ≥ 0); `lsiter` (default 5); `ls_check_jacobians` (default false); `max_refs` (default 15); `check_zero_diagonal` (default false); `zero_diagonal_tol` (default 0); `force_partition` (default 0); `reform_each_time_step` (default true); `reform_augment` (default false); `diverge_reform` (default true); `min_residual` (default 1e-20, ≥ 0); `max_residual` (default 0, ≥ 0); `ctol` (default 0.01); `etol` (default 0.01, ≥ 0); `rtol` (default 0.001, ≥ 0); `rhoi` (default 0); `predictor` (default 0); `force_positive_concentrations` (default true) | `qn_method` (optional), `linear_solver` (optional) |
| `multiphasic` | multiphasic | `symmetric_stiffness` (default 0); `equation_scheme` (default 0); `equation_order` (default 0); `optimize_bw` (default false); `lstol` (default 0.9, ≥ 0); `lsmin` (default 0.01, ≥ 0); `lsiter` (default 5); `ls_check_jacobians` (default false); `max_refs` (default 15); `check_zero_diagonal` (default false); `zero_diagonal_tol` (default 0); `force_partition` (default 0); `reform_each_time_step` (default true); `reform_augment` (default false); `diverge_reform` (default true); `min_residual` (default 1e-20, ≥ 0); `max_residual` (default 0, ≥ 0); `dtol` (default 0.001, ≥ 0); `etol` (default 0.01, ≥ 0); `rtol` (default 0, ≥ 0); `ptol` (default 0.01); `ctol` (default 0.01); `force_positive_concentrations` (default true); `rhoi` (default -2); `alpha` (default 1); `beta` (default 0.25); `gamma` (default 0.5); `logSolve` (default false); `arc_length` (default 0); `arc_length_scale` (default 0) | `qn_method` (optional), `linear_solver` (optional) |
| `multiphasic-FSI` | multiphasic-FSI | `symmetric_stiffness` (default 0); `equation_scheme` (default 0); `equation_order` (default 0); `optimize_bw` (default false); `lstol` (default 0.9, ≥ 0); `lsmin` (default 0.01, ≥ 0); `lsiter` (default 5); `ls_check_jacobians` (default false); `max_refs` (default 15); `check_zero_diagonal` (default false); `zero_diagonal_tol` (default 0); `force_partition` (default 0); `reform_each_time_step` (default true); `reform_augment` (default false); `diverge_reform` (default true); `min_residual` (default 1e-20, ≥ 0); `max_residual` (default 0, ≥ 0); `dtol` (default 0.001); `vtol` (default 0.001); `ftol` (default 0.001); `ctol` (default 0.01); `etol` (default 0.01, ≥ 0); `rtol` (default 0.001, ≥ 0); `rhoi` (default 0); `predictor` (default 0); `min_volume_ratio` (default 0); `order` (default 2); `force_positive_concentrations` (default true) | `qn_method` (optional), `linear_solver` (optional) |
| `polar fluid` | polar fluid | `symmetric_stiffness` (default 0); `equation_scheme` (default 0); `equation_order` (default 0); `optimize_bw` (default false); `lstol` (default 0.9, ≥ 0); `lsmin` (default 0.01, ≥ 0); `lsiter` (default 5); `ls_check_jacobians` (default false); `max_refs` (default 15); `check_zero_diagonal` (default false); `zero_diagonal_tol` (default 0); `force_partition` (default 0); `reform_each_time_step` (default true); `reform_augment` (default false); `diverge_reform` (default true); `min_residual` (default 1e-20, ≥ 0); `max_residual` (default 0, ≥ 0); `vtol` (default 0.001); `gtol` (default 0.001); `ftol` (default 0.001); `etol` (default 0.01); `rtol` (default 0.001); `rhoi` (default 0); `predictor` (default 0); `min_volume_ratio` (default 0); `order` (default 1) | `qn_method` (optional), `linear_solver` (optional) |
| `CG-solid` | solid | `symmetric_stiffness` (default 1); `equation_scheme` (default 0); `equation_order` (default 0); `optimize_bw` (default false); `dtol` (default 1e-06); `etol` (default 0.01); `rtol` (default 0); `min_residual` (default 1e-20); `beta` (default 0.25); `gamma` (default 0.5); `lstol` (default 0.9); `lsmin` (default 1e-15); `lsiter` (default 10); `cgmethod` (default 0); `preconditioner` (default 0) |  |
| `explicit-solid` | solid | `symmetric_stiffness` (default 1); `equation_scheme` (default 0); `equation_order` (default 0); `optimize_bw` (default false); `mass_lumping` (default 2); `dyn_damping` (default 1) |  |
| `solid` | solid | `symmetric_stiffness` (default 1); `equation_scheme` (default 0); `equation_order` (default 0); `optimize_bw` (default false); `lstol` (default 0.9, ≥ 0); `lsmin` (default 0.01, ≥ 0); `lsiter` (default 5); `ls_check_jacobians` (default false); `max_refs` (default 15); `check_zero_diagonal` (default false); `zero_diagonal_tol` (default 0); `force_partition` (default 0); `reform_each_time_step` (default true); `reform_augment` (default false); `diverge_reform` (default true); `min_residual` (default 1e-20, ≥ 0); `max_residual` (default 0, ≥ 0); `dtol` (default 0.001, ≥ 0); `etol` (default 0.01, ≥ 0); `rtol` (default 0, ≥ 0); `rhoi` (default -2); `alpha` (default 1); `beta` (default 0.25); `gamma` (default 0.5); `logSolve` (default false); `arc_length` (default 0); `arc_length_scale` (default 0); `init_accelerations` (default true) | `qn_method` (optional), `linear_solver` (optional) |
| `solid_old` | solid | `symmetric_stiffness` (default 1); `equation_scheme` (default 0); `equation_order` (default 0); `optimize_bw` (default false); `lstol` (default 0.9, ≥ 0); `lsmin` (default 0.01, ≥ 0); `lsiter` (default 5); `ls_check_jacobians` (default false); `max_refs` (default 15); `check_zero_diagonal` (default false); `zero_diagonal_tol` (default 0); `force_partition` (default 0); `reform_each_time_step` (default true); `reform_augment` (default false); `diverge_reform` (default true); `min_residual` (default 1e-20, ≥ 0); `max_residual` (default 0, ≥ 0); `dtol` (default 0.001, ≥ 0); `etol` (default 0.01, ≥ 0); `rtol` (default 0, ≥ 0); `beta` (default 0.25); `gamma` (default 0.5); `use_new_rigid_update` (default false) | `qn_method` (optional), `linear_solver` (optional) |
| `solute` | solute | `symmetric_stiffness` (default 0); `equation_scheme` (default 0); `equation_order` (default 0); `optimize_bw` (default false); `lstol` (default 0.9, ≥ 0); `lsmin` (default 0.01, ≥ 0); `lsiter` (default 5); `ls_check_jacobians` (default false); `max_refs` (default 15); `check_zero_diagonal` (default false); `zero_diagonal_tol` (default 0); `force_partition` (default 0); `reform_each_time_step` (default true); `reform_augment` (default false); `diverge_reform` (default true); `min_residual` (default 1e-20, ≥ 0); `max_residual` (default 0, ≥ 0); `dtol` (default 0.001, ≥ 0); `etol` (default 0.01, ≥ 0); `rtol` (default 0, ≥ 0); `ptol` (default 0.01); `ctol` (default 0.01); `mixed_formulation` (default 0); `rhoi` (default -2); `alpha` (default 1); `beta` (default 0.25); `gamma` (default 0.5); `logSolve` (default false); `arc_length` (default 0); `arc_length_scale` (default 0) | `qn_method` (optional), `linear_solver` (optional) |
| `thermo-fluid` | thermo-fluid | `symmetric_stiffness` (default 0); `equation_scheme` (default 0); `equation_order` (default 0); `optimize_bw` (default false); `lstol` (default 0.9, ≥ 0); `lsmin` (default 0.01, ≥ 0); `lsiter` (default 5); `ls_check_jacobians` (default false); `max_refs` (default 15); `check_zero_diagonal` (default false); `zero_diagonal_tol` (default 0); `force_partition` (default 0); `reform_each_time_step` (default true); `reform_augment` (default false); `diverge_reform` (default true); `min_residual` (default 1e-20, ≥ 0); `max_residual` (default 0, ≥ 0); `vtol` (default 0.001); `ftol` (default 0.001); `ttol` (default 0.001); `etol` (default 0.01, ≥ 0); `rtol` (default 0.001, ≥ 0); `rhoi` (default 0); `predictor` (default 0); `min_volume_ratio` (default 0); `min_abs_temperature` (default 0); `solve_strategy` (default 0); `min_T_drop` (default 0); `min_T_rise` (default 0); `min_T_num` (default 1) | `qn_method` (optional), `linear_solver` (optional) |

## Equation solvers

21 features.

| Name in file | Module | Settings | Holds |
|---|---|---|---|
| `LU` | core | None |  |
| `accelerate` | core | None |  |
| `bicgstab` | core | `print_level` (default 0); `tol` (default 1e-05); `max_iter` (default 0); `fail_max_iters` (default 1) | `pc_left` (optional) |
| `bipn` | core | `maxiter` (default not set); `tol` (default not set); `print_level` (default not set); `use_cg` (default true); `cg_maxiter` (default not set); `cg_tol` (default not set); `cg_check_residual` (default true); `gmres_maxiter` (default not set); `gmres_tol` (default not set); `gmres_check_residual` (default true); `gmres_precondition` (default not set); `do_jacobi` (default true); `precondition_schur` (default not set) |  |
| `block` | core | `max_iter` (default 150); `print_level` (default 0); `tol` (default 1e-08); `fail_max_iter` (default true); `solution_method` (default 0); `zero_initial_guess` (default true) |  |
| `boomeramg` | core | None |  |
| `cg` | core | `print_level` (default 0); `tol` (default 1e-05); `max_iter` (default 0); `fail_max_iters` (default true) | `pc_left` (optional) |
| `diagonal` | core | None |  |
| `feast` | core | `m0` (default not set); `emin` (default not set); `emax` (default not set) |  |
| `fgmres` | core | `max_iter` (default 0); `print_level` (default 0); `check_residual` (default true); `max_restart` (default 0); `tol` (default 0); `abs_tol` (default 0); `fail_max_iters` (default true) | `pc_left` (optional), `pc_right` (optional) |
| `hypre_gmres` | core | None |  |
| `hypre_pcg_amg` | core | None |  |
| `ichol` | core | None |  |
| `ilu0` | core | `replace_zero_diagonal` (default true); `zero_threshold` (default 1e-16); `zero_replace` (default 1e-10) |  |
| `ilut` | core | `maxfill` (default 1); `filltol` (default 1e-16); `replace_zero_diagonal` (default true); `zero_threshold` (default 1e-16); `zero_replace` (default 1e-10) |  |
| `pardiso-project` | core | `print_condition_number` (default not set); `precondition` (default not set) |  |
| `schur` | core | `print_level` (default 0); `schur_block` (default 0); `do_jacobi` (default false); `zero_D_block` (default false); `schur_pc` (default 0) | `A_solver`, `schur_solver`, `schur_A_solver` |
| `skyline` | core | None |  |
| `strategy` | core | `strategy` (default 0); `max_condition_number` (default 0); `print_condition_number` (default false) | `solver1`, `solver2` |
| `superlu_mt` | core | None |  |
| `test` | core | None |  |

## Iteration and time steps

6 features.

| Name in file | Module | Settings | Holds |
|---|---|---|---|
| `BFGS` | core | `max_ups` (default 10); `max_buffer_size` (default 0); `cycle_buffer` (default true); `cmax` (default 100000, ≥ 0) |  |
| `Broyden` | core | `max_ups` (default 10); `max_buffer_size` (default 0); `cycle_buffer` (default true); `cmax` (default 100000, ≥ 0) |  |
| `JFNK` | core | `jfnk_eps` (default 1e-06) |  |
| `default` | core | `max_retries` (default 5); `opt_iter` (default 11); `dtmin` (default 0); `dtmax` (default 0.1); `aggressiveness` (default 0); `cutback` (default 0.5); `dtforce` (default false) |  |
| `full Newton` | core | None |  |
| `modified Newton` | core | None |  |

## Element formulations

38 features.

| Name in file | Module | Settings | Holds |
|---|---|---|---|
| `biphasic-shell` | biphasic | `shell_thickness` (default 0); `shell_normal_nodal` (default true); `secant_stress` (default false); `secant_tangent` (default false); `secant_permeability_tangent` (default false) | `mat_axis` (optional) |
| `biphasic-solid` | biphasic | `secant_stress` (default false); `secant_tangent` (default false); `secant_permeability_tangent` (default false) | `mat_axis` (optional) |
| `fluid-3D` | fluid | None | `mat_axis` (optional) |
| `biphasic-FSI-3D` | fluid-FSI | None | `mat_axis` (optional) |
| `fluid-FSI-3D` | fluid-FSI | None | `mat_axis` (optional) |
| `fluid-solutes-3D` | fluid-solutes | None | `mat_axis` (optional) |
| `solutes-3D` | fluid-solutes | None | `mat_axis` (optional) |
| `multiphasic-shell` | multiphasic | `shell_thickness` (default 0); `shell_normal_nodal` (default true) | `mat_axis` (optional) |
| `multiphasic-solid` | multiphasic | None | `mat_axis` (optional) |
| `multiphasic-FSI-3D` | multiphasic-FSI | None | `mat_axis` (optional) |
| `polar-fluid-3D` | polar fluid | None | `mat_axis` (optional) |
| `deformable-spring` | solid | `k_bend` (default 0); `k_stab` (default 0) |  |
| `deformable-spring2` | solid | None |  |
| `discrete` | solid | None |  |
| `elastic-mm-solid` | solid | None | `mat_axis` (optional) |
| `elastic-mm-solid2O` | solid | None | `mat_axis` (optional) |
| `elastic-shell` | solid | `shell_thickness` (default 0); `shell_normal_nodal` (default true); `secant_stress` (default false); `secant_tangent` (default false) | `mat_axis` (optional) |
| `elastic-shell-ans` | solid | `shell_thickness` (default 0); `shell_normal_nodal` (default true); `secant_stress` (default false); `secant_tangent` (default false) | `mat_axis` (optional) |
| `elastic-shell-eas` | solid | `shell_thickness` (default 0); `shell_normal_nodal` (default true); `secant_stress` (default false); `secant_tangent` (default false) | `mat_axis` (optional) |
| `elastic-shell-old` | solid | None | `mat_axis` (optional) |
| `elastic-solid` | solid | `elem_type`; `secant_stress` (default false); `secant_tangent` (default false) | `mat_axis` (optional) |
| `elastic-solid2O` | solid | None | `mat_axis` (optional) |
| `elastic-truss` | solid | `cross_sectional_area` (default 0); `v` (default 0.5) |  |
| `linear-beam` | solid | None |  |
| `linear-truss` | solid | `cross_sectional_area` (default 0) |  |
| `remodeling-solid` | solid | None | `mat_axis` (optional) |
| `rigid-shell` | solid | `shell_thickness` (default 0) | `mat_axis` (optional) |
| `rigid-shell-old` | solid | None | `mat_axis` (optional) |
| `rigid-solid` | solid | None | `mat_axis` (optional) |
| `sri-solid` | solid | None | `mat_axis` (optional) |
| `three-field-shell` | solid | `shell_thickness` (default 0); `shell_normal_nodal` (default true); `secant_stress` (default false); `secant_tangent` (default false); `laugon` (default false); `atol` (default 0.01); `minaug` (default 0); `maxaug` (default 0) | `mat_axis` (optional) |
| `three-field-solid` | solid | `laugon` (default false); `atol` (default 0.01); `minaug` (default 0); `maxaug` (default 0) | `mat_axis` (optional) |
| `udg-hex` | solid | `hg` (default 1) | `mat_axis` (optional) |
| `ut4-solid` | solid | `alpha` (default 0.05); `iso_stab` (default false) | `mat_axis` (optional) |
| `biphasic-solute-shell` | solute | `shell_thickness` (default 0); `shell_normal_nodal` (default true) | `mat_axis` (optional) |
| `biphasic-solute-solid` | solute | None | `mat_axis` (optional) |
| `triphasic-solid` | solute | None | `mat_axis` (optional) |
| `thermo-fluid-3D` | thermo-fluid | None | `mat_axis` (optional) |

## Mesh changes during a run

24 features.

| Name in file | Module | Settings | Holds |
|---|---|---|---|
| `element data` | core | `element_data` |  |
| `element_selection` | core | `value` (default 1); `element_list` |  |
| `erosion` | core | `max_iters` (default -1); `max_elems` (default 0); `sort` (default 0); `remove_islands` (default false); `erode_surfaces` (default 1) | `criterion` |
| `hex_refine` | core | `max_iters` (default -1); `max_elements` (default -1); `map_data` (default false); `nnc` (default 8); `nsdim` (default 3); `transfer_method` (default 0); `max_elem_refine` (default 0); `max_value` (default 0) | `criterion` |
| `hex_refine2d` | core | `max_iters` (default -1); `max_elements` (default -1); `map_data` (default false); `nnc` (default 8); `nsdim` (default 3); `transfer_method` (default 0); `max_elem_refine` (default 0); `max_value` (default 0) | `criterion` |
| `math` | core | `math` |  |
| `max_variable` | core | `dof` (default -1) |  |
| `mean-ratio` | core | `min_quality` (default 1) |  |
| `min-max filter` | core | `min` (default -1e+37); `max` (default 1e+37); `clamp` (default true) | `data` |
| `mmg_remesh` | core | `max_iters` (default -1); `max_elements` (default 0); `map_data` (default false); `nnc` (default 8); `nsdim` (default 3); `transfer_method` (default 1); `min_element_size` (default 0); `hausdorff` (default 0.01); `gradation` (default 1.3); `relative_size` (default true); `mesh_coarsen` (default false); `normalize_data` (default false) | `criterion`, `size_function` (optional) |
| `relative error` | core | `error` (default 0) | `data` |
| `scaled Jacobian` | core | `min_quality` (default 1) |  |
| `test_refine` | core | `max_iters` (default -1); `max_elements` (default -1); `map_data` (default false); `nnc` (default 8); `nsdim` (default 3); `transfer_method` (default 0) |  |
| `tet-quality` | core | `min_quality` (default 0) |  |
| `tet_refine` | core | `max_iters` (default -1); `max_elements` (default -1); `map_data` (default false); `nnc` (default 8); `nsdim` (default 3); `transfer_method` (default 0) |  |
| `fluid shear stress` | fluid | None |  |
| `fsi-volume-erosion` | fluid | `min_volume_ratio` (default 0, > 0); `max_elems` (default 0); `max_iters` (default -1); `metric` (default 0) |  |
| `contact gap` | solid | `gap` (default 0) |  |
| `damage` | solid | None |  |
| `relative volume` | solid | None |  |
| `spring force` | solid | None |  |
| `spring stretch` | solid | None |  |
| `strain` | solid | `metric` (default 0) |  |
| `stress` | solid | `metric` (default 0) |  |

## Values that vary in space and time

34 features.

| Name in file | Module | Settings | Holds |
|---|---|---|---|
| `angles` | core | `theta`; `phi` |  |
| `angles` | core | `theta`; `phi` |  |
| `const` | core | `value` (default 0) |  |
| `const` | core | `const` (default 0) |  |
| `const` | core | `const` |  |
| `const` | core | `const` |  |
| `cylindrical` | core | `center`; `axis`; `vector` |  |
| `cylindrical` | core | `center`; `axis`; `vector` |  |
| `image map` | core | `range_min`; `range_max`; `blur` (default 0) | `image` |
| `image map` | core | `range_min`; `range_max` | `image`, `transform` |
| `linear ramp` | core | `slope` (default 0); `intercept` (default 0) |  |
| `local` | core | `local` |  |
| `local` | core | `local` |  |
| `map` | core | None |  |
| `map` | core | `map` |  |
| `map` | core | `map` |  |
| `map` | core | `map` |  |
| `math` | core | `math` |  |
| `math` | core | `math` |  |
| `math` | core | `math` |  |
| `math` | core | `math` |  |
| `parabolic map` | core | `value` (default 1) |  |
| `point` | core | `interpolate` (default 0); `extend` (default 0); `log` (default false); `points` |  |
| `polar` | core | `center`; `axis`; `vector1`; `vector2`; `radius1` (default 0); `radius2` (default 1) |  |
| `scale` | core | `scale` (default 1) |  |
| `spherical` | core | `center`; `vector` |  |
| `spherical` | core | `center`; `vector` |  |
| `step` | core | `x0` (default 0); `left_val` (default 0); `right_val` (default 1) |  |
| `surface-to-surface map` | core | None | `function`, `bottom_surface` (optional), `top_surface` (optional) |
| `surface-to-surface vector` | core | `normal`; `cross` (default false); `in_angle` (default 0); `out_angle` (default 0); `smooth_iters` (default not set) | `surface1` (optional), `surface2` (optional) |
| `user` | core | None |  |
| `vector` | core | `vector` |  |
| `vector` | core | `a`; `d` |  |
| `defgrad` | solid | `node_displacement_map` |  |

## Plot outputs

288 features.

| Module | Names |
|---|---|
| biphasic | `contact gap`, `effective elasticity`, `effective fluid pressure`, `effective friction coefficient`, `effective shell fluid pressure`, `fluid flow rate`, `fluid flux`, `fluid force`, `fluid force2`, `fluid load support`, `fluid pressure`, `local fluid load support`, `nodal fluid flux`, `permeability`, `porosity`, `pressure gap`, `referential solid volume fraction`, `solid stress`, `specific strain energy` |
| core | `field`, `mean-ratio`, `mesh_data`, `parameter`, `pid controller`, `scaled-Jacobian`, `tet-quality` |
| fluid | `dilatation gradient`, `displacement`, `effective fluid pressure`, `elastic fluid pressure`, `fluid acceleration`, `fluid body force`, `fluid bulk modulus`, `fluid density`, `fluid density rate`, `fluid dilatation`, `fluid element angular momentum`, `fluid element center of mass`, `fluid element kinetic energy`, `fluid element linear momentum`, `fluid element strain energy`, `fluid energy density`, `fluid flow rate`, `fluid flux`, `fluid heat supply density`, `fluid kinetic energy density`, `fluid mass flow rate`, `fluid pressure`, `fluid pressure tangent strain`, `fluid rate of deformation`, `fluid relative Reynolds number`, `fluid shear stress error`, `fluid shear viscosity`, `fluid specific entropy`, `fluid specific free energy`, `fluid specific free enthalpy`, `fluid specific gauge enthalpy`, `fluid specific internal energy`, `fluid specific strain energy`, `fluid strain energy density`, `fluid stress`, `fluid stress power density`, `fluid surface energy flux`, `fluid surface force`, `fluid surface pressure`, `fluid surface traction power`, `fluid velocity`, `fluid volume ratio`, `fluid volume ratio gradient`, `fluid vorticity`, `nodal fluid flux`, `nodal fluid velocity`, `permeability`, `porosity`, `relative fluid velocity`, `solid stress`, `solid volume fraction` |
| fluid-solutes | `solute relative Peclet number` |
| multiphasic | `osmotic coefficient`, `receptor-ligand concentration`, `sbm areal concentration`, `sbm concentration`, `sbm referential apparent density` |
| polar fluid | `fluid surface moment`, `nodal polar fluid angular velocity`, `polar fluid angular velocity`, `polar fluid couple stress`, `polar fluid regional angular velocity`, `polar fluid relative angular velocity`, `polar fluid stress` |
| solid | `Almansi strain`, `Deshpande-Fleck stress`, `Drucker shear stress`, `Drucker-Prager stress`, `Euler angle`, `G norm`, `Lagrange strain`, `PK1 norm`, `PK1 stress`, `PK2 stress`, `QK1 norm`, `RVE generations`, `RVE recruitment`, `RVE reforming bonds`, `RVE strain`, `SPR Lagrange strain`, `SPR infinitesimal strain`, `SPR prestrain correction`, `SPR principal stress`, `SPR relative volume`, `SPR stress`, `SPR-P1 stress`, `acceleration`, `beam curvature`, `beam reference stress`, `beam reference stress couple`, `beam strain`, `beam stress`, `beam stress couple`, `body force`, `contact area`, `contact force`, `contact gap`, `contact penalty`, `contact pressure`, `contact status`, `contact stick`, `contact traction`, `continuous damage`, `continuous damage D1`, `continuous damage D2`, `continuous damage D2beta`, `continuous damage D3`, `continuous damage Ds`, `continuous damage P`, `continuous damage Psi0`, `continuous damage beta`, `continuous damage gamma`, `current element angular momentum`, `current element center of mass`, `current element kinetic energy`, `current element linear momentum`, `current element strain energy`, `damage`, `deformation gradient`, `density`, `deviatoric elasticity`, `deviatoric fiber stretch`, `deviatoric strain energy density`, `deviatoric strong bond SED`, `deviatoric weak bond SED`, `discrete element direction`, `discrete element elongation`, `discrete element force`, `discrete element length`, `discrete element percent elongation`, `discrete element signed force`, `discrete element strain energy`, `discrete element stretch`, `displacement`, `edge contact gap`, `elasticity`, `element angular momentum`, `element center of mass`, `element kinetic energy`, `element linear momentum`, `element strain energy`, `element stress power`, `enclosed volume`, `enclosed volume change`, `facet area`, `fatigue bond fraction`, `fiber stretch`, `fiber vector`, `growth Lagrange strain`, `growth infinitesimal strain`, `growth left Hencky`, `growth left stretch`, `growth relative volume`, `growth right Hencky`, `growth right stretch`, `ideal gas pressure`, `in-situ target stretch`, `incremental displacement`, `infinitesimal strain`, `intact bond fraction`, `kinetic energy density`, `left Cauchy-Green`, `left Hencky`, `left stretch`, `material axes`, `micro energy`, `mixture deviatoric strain energy density`, `mixture specific strain energy`, `mixture strain energy density`, `mixture stress`, `mortar-gap`, `nodal acceleration`, `nodal contact gap`, `nodal contact pressure`, `nodal contact traction`, `nodal shell director`, `nodal strain`, `nodal stress`, `nodal surface traction`, `nodal vector gap`, `nodal velocity`, `octahedral plastic strain`, `plastic yield stress`, `plasticity heat supply density`, `prestrain compatibility`, `prestrain correction`, `prestrain stretch`, `prestrain stretch error`, `rate of deformation`, `reaction forces`, `relative volume`, `right Cauchy-Green`, `right Hencky`, `right stretch`, `rigid acceleration`, `rigid angular acceleration`, `rigid angular momentum`, `rigid angular position`, `rigid angular velocity`, `rigid force`, `rigid kinetic energy`, `rigid linear momentum`, `rigid position`, `rigid rotation vector`, `rigid torque`, `rigid velocity`, `rotation`, `s norm`, `scalar surface load`, `shell bottom nodal strain`, `shell bottom nodal stress`, `shell bottom strain`, `shell bottom stress`, `shell director`, `shell displacement`, `shell relative volume`, `shell strain`, `shell thickness`, `shell top nodal strain`, `shell top nodal stress`, `shell top strain`, `shell top stress`, `specific strain energy`, `strain energy density`, `stress`, `stress error`, `strong bond SED`, `surface area`, `surface reaction force`, `surface reaction moment`, `surface traction`, `total angular momentum`, `total energy`, `total linear momentum`, `truss stretch`, `uncoupled pressure`, `ut4 nodal stress`, `vector gap`, `velocity`, `volume fraction`, `weak bond SED`, `yielded bond fraction` |
| solute | `concentration gap`, `current density`, `effective shell solute concentration`, `effective solute concentration`, `electric potential`, `fixed charge density`, `osmolarity`, `partition coefficient`, `referential fixed charge density`, `solute concentration`, `solute flux`, `solute volumetric flux` |
| thermo-fluid | `fluid heat flux`, `fluid isobaric specific heat capacity`, `fluid isochoric specific heat capacity`, `fluid pressure tangent temperature`, `fluid relative thermal Peclet number`, `fluid temperature`, `fluid thermal conductivity`, `nodal fluid temperature` |

## Number outputs

434 features.

| Module | Names |
|---|---|
| biphasic | `Kpxx`, `Kpxy`, `Kpxz`, `Kpyy`, `Kpyz`, `Kpzz`, `esxx`, `esxy`, `esxz`, `esyy`, `esyz`, `eszz`, `p`, `porosity`, `wx`, `wy`, `wz` |
| core | `V`, `_math`, `avg`, `facet area`, `integrate`, `pct`, `solution_norm`, `volume`, `volume`, `volume change` |
| fluid | `fJ`, `fax`, `fay`, `faz`, `fd`, `fdxx`, `fdxy`, `fdxz`, `fdyy`, `fdyz`, `fdzz`, `fmxs`, `fp`, `fs1`, `fs2`, `fs3`, `fsp`, `fsxx`, `fsxy`, `fsxz`, `fsyy`, `fsyz`, `fszz`, `fvx`, `fvy`, `fvz`, `fwx`, `fwy`, `fwz`, `fx`, `fy`, `fz`, `nfvx`, `nfvy`, `nfvz` |
| multiphasic | `Iex`, `Iey`, `Iez`, `c1_integral`, `c2_integral`, `c3_integral`, `c4_integral`, `c5_integral`, `c6_integral`, `c7_integral`, `c8_integral`, `psi`, `sbm1`, `sbm1_integral`, `sbm1_referential_apparent_density`, `sbm2`, `sbm2_integral`, `sbm2_referential_apparent_density`, `sbm3`, `sbm3_integral`, `sbm3_referential_apparent_density`, `sbm4`, `sbm4_integral`, `sbm4_referential_apparent_density`, `sbm5`, `sbm5_integral`, `sbm5_referential_apparent_density`, `sbm6`, `sbm6_integral`, `sbm6_referential_apparent_density`, `sbm7`, `sbm7_integral`, `sbm7_referential_apparent_density`, `sbm8`, `sbm8_integral`, `sbm8_referential_apparent_density` |
| solid | `D`, `E1`, `E2`, `E3`, `EulerX`, `EulerY`, `EulerZ`, `Ex`, `Exy`, `Exz`, `Ey`, `Eyz`, `Ez`, `FHAsx`, `FHAsy`, `FHAsz`, `FHAtd`, `FHAwm`, `FHAwx`, `FHAwy`, `FHAwz`, `Fde.x`, `Fde.y`, `Fde.z`, `Ft_xx`, `Ft_xy`, `Ft_xz`, `Ft_yx`, `Ft_yy`, `Ft_yz`, `Ft_zx`, `Ft_zy`, `Ft_zz`, `Fx`, `Fxx`, `Fxy`, `Fxz`, `Fy`, `Fyx`, `Fyy`, `Fyz`, `Fz`, `Fzx`, `Fzy`, `Fzz`, `H1`, `H2`, `H3`, `Hx`, `Hxy`, `Hxz`, `Hy`, `Hyz`, `Hz`, `IHAsx`, `IHAsy`, `IHAsz`, `IHAtd`, `IHAwm`, `IHAwx`, `IHAwy`, `IHAwz`, `J`, `KE`, `Mx`, `My`, `Mz`, `Pxx`, `Pxy`, `Pxz`, `Pyx`, `Pyy`, `Pyz`, `Pzx`, `Pzy`, `Pzz`, `R11`, `R12`, `R13`, `R21`, `R22`, `R23`, `R31`, `R32`, `R33`, `RCFx`, `RCFy`, `RCFz`, `RCMx`, `RCMy`, `RCMz`, `RCthx`, `RCthy`, `RCthz`, `RCx`, `RCy`, `RCz`, `Rx`, `Ry`, `Rz`, `Sx`, `Sxy`, `Sxz`, `Sy`, `Syz`, `Sz`, `U1`, `U2`, `U3`, `Ux`, `Uxy`, `Uxz`, `Uy`, `Uyz`, `Uz`, `V1`, `V2`, `V3`, `Vx`, `Vxy`, `Vxz`, `Vy`, `Vyz`, `Vz`, `alx`, `aly`, `alz`, `ax`, `ax`, `ay`, `ay`, `az`, `az`, `constrained volume`, `contact area`, `contact gap`, `contact pressure`, `contact_traction.x`, `contact_traction.y`, `contact_traction.z`, `cxxxx`, `cxxxy`, `cxxxz`, `cxxyy`, `cxxyz`, `cxxzz`, `cxyxy`, `cxyxz`, `cxyyz`, `cxzxz`, `cyyxy`, `cyyxz`, `cyyyy`, `cyyyz`, `cyyzz`, `cyzxz`, `cyzyz`, `czzxy`, `czzxz`, `czzyz`, `czzzz`, `damage_1`, `damage_2`, `damage_3`, `damage_4`, `damage_5`, `damage_6`, `damage_7`, `damage_8`, `devsed`, `discrete element elongation`, `discrete element force`, `discrete element stretch`, `effective left Hencky`, `effective left stretch`, `effective right Hencky`, `effective right stretch`, `effective strain`, `effective stress`, `ex`, `exy`, `exz`, `ey`, `eyz`, `ez`, `fiber_stretch`, `fiber_x`, `fiber_y`, `fiber_z`, `h1`, `h2`, `h3`, `hx`, `hxy`, `hxz`, `hy`, `hyz`, `hz`, `max contact gap`, `max shear strain`, `mixture_stress\[0].xx`, `mixture_stress\[0].xy`, `mixture_stress\[0].xz`, `mixture_stress\[0].yy`, `mixture_stress\[0].yz`, `mixture_stress\[0].zz`, `mixture_stress\[1].xx`, `mixture_stress\[1].xy`, `mixture_stress\[1].xz`, `mixture_stress\[1].yy`, `mixture_stress\[1].yz`, `mixture_stress\[1].zz`, `mixture_stress\[2].xx`, `mixture_stress\[2].xy`, `mixture_stress\[2].xz`, `mixture_stress\[2].yy`, `mixture_stress\[2].yz`, `mixture_stress\[2].zz`, `normalized internal energy`, `omx`, `omy`, `omz`, `ops`, `qw`, `qx`, `qy`, `qz`, `rcFHAsx`, `rcFHAsy`, `rcFHAsz`, `rcFHAtd`, `rcFHAwm`, `rcFHAwx`, `rcFHAwy`, `rcFHAwz`, `rcIHAsx`, `rcIHAsy`, `rcIHAsz`, `rcIHAtd`, `rcIHAwm`, `rcIHAwx`, `rcIHAwy`, `rcIHAwz`, `s1`, `s1x`, `s1y`, `s1z`, `s2`, `s2x`, `s2y`, `s2z`, `s3`, `s3x`, `s3y`, `s3z`, `sed`, `sx`, `sxy`, `sxz`, `sy`, `syz`, `sz`, `thx`, `thy`, `thz`, `total energy`, `ux`, `uy`, `uz`, `volume pressure`, `vx`, `vx`, `vy`, `vy`, `vz`, `vz`, `wf`, `wi`, `wy`, `x`, `x`, `x`, `y`, `y`, `y`, `z`, `z`, `z` |
| solute | `c`, `c`, `c1`, `c2`, `c3`, `c4`, `c5`, `c6`, `c7`, `c8`, `cF`, `ce1`, `ce2`, `ce3`, `ce4`, `ce5`, `ce6`, `ce7`, `ce8`, `crc`, `j1x`, `j1y`, `j1z`, `j2x`, `j2y`, `j2z`, `j3x`, `j3y`, `j3z`, `j4x`, `j4y`, `j4z`, `j5x`, `j5y`, `j5z`, `j6x`, `j6y`, `j6z`, `j7x`, `j7y`, `j7z`, `j8x`, `j8y`, `j8z`, `jx`, `jy`, `jz`, `pe` |

## Other

25 features.

| Name in file | Module | Settings | Holds |
|---|---|---|---|
| `box blur` | core | `blur` (default 0); `iterations` (default 0); `normalize_values` (default false); `voxel_resolution` |  |
| `child_dof` | core | `dof` (default -1); `node` (default -1); `value` (default 1) |  |
| `element_data` | core | None |  |
| `face_data` | core | None |  |
| `iterative blur` | core | `blur` (default 0); `normalize_values` (default false) |  |
| `levmar` | core | `obj_tol` (default 0.001); `f_diff_scale` (default 0.001); `max_iter` (default 100); `print_cov` (default false) |  |
| `linear_constraint` | core | None | `node` |
| `material test` | core | None |  |
| `node` | core | `id` (default 0); `bc` (default 0); `node` (default 0) |  |
| `node_data` | core | None |  |
| `nrrd` | core | `file` |  |
| `parameter_sweep_param` | core | `param_name`; `min` (default 0); `max` (default 0); `step` (default 0) |  |
| `powell` | core | None |  |
| `raw` | core | `file`; `format` (default 0); `size`; `endianess` (default false) |  |
| `rigid_connector_data` | core | None |  |
| `scan` | core | None |  |
| `script` | core | None |  |
| `surface` | core | None |  |
| `ambient_concentration` | multiphasic | `sol` (default -1); `ambient_concentration` (default 0) |  |
| `solid_bound` | multiphasic | `density` (M/L^3, default 1); `molar_mass` (M/n, default 1); `charge_number` (default 0) |  |
| `fiber-odf` | solid | `shp_harmonics`; `position` |  |
| `probe` | solid | `element_id` (default -1); `gausspt` (default -1); `file`; `debug` (default false) |  |
| `rigid_body_data` | solid | None |  |
| `rigid_cable_point` | solid | `rigid_body_id` (default not set); `position` |  |
| `solute` | solute | `density` (M/L^3, default 1); `molar_mass` (M/n, default 1); `charge_number` (default 0) |  |

