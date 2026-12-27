# FEBio conditions, loads, and contact

This page is produced from FEBio 4.13 itself, by asking it for every registered feature. Do not edit it by
hand. Units are FEBio's own symbols: `M` mass, `L` length, `t` time, `T` temperature, `P` pressure, `F` force,
`n` amount, `d` degrees, `r` radians. "Default not set" means FEBio leaves the value undefined, so our adapter must
always write it. "Holds" lists other features that go inside this one.

## Boundary conditions

49 features.

| Name in file | Module | Settings | Holds |
|---|---|---|---|
| `prescribed fluid pressure` | biphasic | `value` (P); `relative` (default false) |  |
| `prescribed shell fluid pressure` | biphasic | `value`; `relative` (default false) |  |
| `zero fluid pressure` | biphasic | None |  |
| `fix` | core | `dofs` |  |
| `linear constraint` | core | `dof` (default -1); `node` (default -1); `offset` (default 0) | `child_dof` |
| `prescribe` | core | `relative` (default false); `scale`; `dof` (default -1) |  |
| `fluid RC` | fluid | `R` (F.t/L^5, default 0); `initial_pressure` (P, default 0); `capacitance` (L^5/F, default 0); `Bernoulli` (default false) |  |
| `fluid RCR` | fluid | `R` (F.t/L^5, default 0); `Rd` (F.t/L^5, default 0); `initial_pressure` (P, default 0); `pressure_offset` (P, default 0); `capacitance` (L^5/F, default 0) |  |
| `fluid coronary outflow` | fluid | `Ra` (F.t/L^5, default 0); `Ca` (L^5/F, default 0); `Ra-micro` (F.t/L^5, default 0); `Cim` (L^5/F, default 0); `Rv` (F.t/L^5, default 0); `Rv-micro` (F.t/L^5, default 0); `initial_pressure` (P, default 0) | `Pmi` (optional), `PRA` (optional) |
| `fluid pressure` | fluid | `pressure` (P) |  |
| `fluid resistance` | fluid | `R` (F.t/L^5, default 0); `pressure_offset` (P, default 0) |  |
| `fluid rotational velocity` | fluid | `relative` (default false); `angular_speed` (default 0); `axis`; `origin` |  |
| `prescribed fluid dilatation` | fluid | `value`; `relative` (default false) |  |
| `prescribed fluid velocity` | fluid | `dof` (default -1); `value` (L/t); `relative` (default false) |  |
| `zero fluid dilatation` | fluid | None |  |
| `zero fluid velocity` | fluid | `wx_dof` (default false); `wy_dof` (default false); `wz_dof` (default false) |  |
| `fluid RCR` | fluid-solutes | `R` (F.t/L^5, default 0); `Rd` (F.t/L^5, default 0); `initial_pressure` (P, default 0); `pressure_offset` (P, default 0); `capacitance` (L^5/F, default 0) |  |
| `fluid pressure` | fluid-solutes | `pressure` (P) |  |
| `fluid resistance` | fluid-solutes | `R` (F.t/L^5, default 0); `pressure_offset` (P, default 0) |  |
| `matching_osm_coef` | multiphasic | `ambient_pressure` (default 0); `ambient_osmolarity` (default 0); `shell_bottom` (default false) |  |
| `fluid pressure` | multiphasic-FSI | `pressure` (P) |  |
| `prescribed fluid angular velocity` | polar fluid | `dof` (default -1); `value` (r/t); `relative` (default false) |  |
| `zero fluid angular velocity` | polar fluid | `gx_dof` (default false); `gy_dof` (default false); `gz_dof` (default false) |  |
| `displacement script` | solid | `relative` (default false) | `script` (optional) |
| `normal displacement` | solid | `scale` (default 0); `surface_hint` (default 0); `relative` (default false) |  |
| `prescribed deformation` | solid | `relative` (default false); `scale` (default 1); `F` |  |
| `prescribed deformation 2O` | solid | `relative` (default false); `scale` (default 1); `F`; `G`; `reference` (default -1) |  |
| `prescribed displacement` | solid | `dof` (default -1); `value` (L); `relative` (default false) |  |
| `prescribed rotation` | solid | `dof` (default -1); `value` (r); `relative` (default false) |  |
| `prescribed shell displacement` | solid | `dof` (default -1); `value` (L); `relative` (default false) |  |
| `rigid` | solid | `rb` (default -1); `clamp_shells` (default true) |  |
| `rigid deformation` | solid | `relative` (default false); `pos`; `rot` |  |
| `rigid_displacement` | solid | `rb` (default -1); `dof` (default -1); `value` (L, default 0); `relative` (default false) |  |
| `rigid_euler_angles` | solid | `rb` (default -1); `convention` (default 0); `Ex` (d, default 0); `Ey` (d, default 0); `Ez` (d, default 0) |  |
| `rigid_fixed` | solid | `rb` (default -1); `Rx_dof` (default false); `Ry_dof` (default false); `Rz_dof` (default false); `Ru_dof` (default false); `Rv_dof` (default false); `Rw_dof` (default false) |  |
| `rigid_fixed_old` | solid | `rb` (default -1); `dofs` |  |
| `rigid_prescribed_old` | solid | `rb` (default -1); `dof` (default -1); `value` (default 0); `relative` (default false) |  |
| `rigid_rotation` | solid | `rb` (default -1); `dof` (default -1); `value` (r, default 0); `relative` (default false) |  |
| `rigid_rotation_vector` | solid | `rb` (default -1); `vx` (r, default 0); `vy` (r, default 0); `vz` (r, default 0) |  |
| `zero displacement` | solid | `x_dof` (default false); `y_dof` (default false); `z_dof` (default false) |  |
| `zero rotation` | solid | `u_dof` (default false); `v_dof` (default false); `w_dof` (default false) |  |
| `zero shell displacement` | solid | `sx_dof` (default false); `sy_dof` (default false); `sz_dof` (default false) |  |
| `actual fluid pressure` | solute | `pressure` (P); `shell_bottom` (default false) |  |
| `prescribed concentration` | solute | `dof` (default -1); `value` (c); `relative` (default false) |  |
| `zero concentration` | solute | `c_dof` (default -1) |  |
| `fluid pressure` | thermo-fluid | `pressure` (P) |  |
| `natural temperature` | thermo-fluid | None |  |
| `prescribed fluid temperature` | thermo-fluid | `value` (R); `relative` (default false) |  |
| `zero fluid temperature` | thermo-fluid | None |  |

## Starting conditions

18 features.

| Name in file | Module | Settings | Holds |
|---|---|---|---|
| `initial concentration` | biphasic | `dof` (default -1); `value` (c) |  |
| `initial fluid pressure` | biphasic | `value` |  |
| `initial shell concentration` | biphasic | `dof` (default -1); `value` |  |
| `initial shell fluid pressure` | biphasic | `value` |  |
| `init_dof` | core | `dof` (default -1); `value` |  |
| `initial fluid dilatation` | fluid | `value` |  |
| `initial fluid pressure` | fluid | `value` (P) |  |
| `initial fluid velocity` | fluid | `value` (L/t) |  |
| `initial fluid angular velocity` | polar fluid | `value` (r/t) |  |
| `displacement` | solid | `value` (L) |  |
| `initial_rigid_angular_velocity` | solid | `rb` (default -1); `value` (r/t) |  |
| `initial_rigid_velocity` | solid | `rb` (default -1); `value` (L/t) |  |
| `prestrain` | solid | `init` (default true); `reset` (default true) |  |
| `rigid kinematics` | solid | `velocity` (L/t); `angular_velocity` (r/t); `center_of_rotation` (L) |  |
| `shell velocity` | solid | `value` |  |
| `velocity` | solid | `value` (L/t) |  |
| `initial fluid pressure and temperature` | thermo-fluid | `pressure` (P); `temperature` (R) |  |
| `initial fluid temperature` | thermo-fluid | `value` (R) |  |

## Loads

75 features.

| Name in file | Module | Settings | Holds |
|---|---|---|---|
| `fluidflux` | biphasic | `flux`; `linear` (default false); `shell_bottom` (default false); `mixture` (default false) |  |
| `nodal fluidflux` | biphasic | `relative` (default false); `value` |  |
| `pressure_stabilization` | biphasic | `stabilize` (default true) |  |
| `nodal_load` | core | `relative` (default false); `dof` (default -1); `scale` |  |
| `fluid RC` | fluid | `R` (default 0); `initial_pressure` (default 0); `capacitance` (default 0); `Bernoulli` (default false) |  |
| `fluid RCR` | fluid | `R` (F.t/L^5, default 0); `Rd` (F.t/L^5, default 0); `initial_pressure` (P, default 0); `pressure_offset` (P, default 0); `capacitance` (L^5/F, default 0) |  |
| `fluid backflow stabilization` | fluid | `beta` (default 1) |  |
| `fluid body force` | fluid | `force` (F/M) |  |
| `fluid centrifugal force` | fluid | `angular_speed` (r/t, default 0); `rotation_axis`; `rotation_center` (L) |  |
| `fluid mixture viscous traction` | fluid | `scale` (default 1); `traction` |  |
| `fluid moving frame` | fluid | `ax` (default 0); `ay` (default 0); `az` (default 0); `wx` (default 0); `wy` (default 0); `wz` (default 0); `frame` (default 0); `wt` (r/t); `Wt` (r/t); `rt` (r) |  |
| `fluid normal traction` | fluid | `traction` |  |
| `fluid normal velocity` | fluid | `velocity` (L/t); `prescribe_nodal_velocities` (default true); `parabolic` (default false); `prescribe_rim_pressure` (default false) |  |
| `fluid pressure` | fluid | `pressure` (default 0) |  |
| `fluid resistance` | fluid | `R` (F.t/L^5, default 0); `pressure_offset` (P, default 0) |  |
| `fluid tangential damping` | fluid | `penalty` (default 0) |  |
| `fluid tangential stabilization` | fluid | `beta` (default 1) |  |
| `fluid velocity` | fluid | `scale` (default 1); `velocity` |  |
| `fluid viscous traction` | fluid | `scale` (default 1); `traction` |  |
| `biphasic-FSI traction` | fluid-FSI | `shell_bottom` (default false) |  |
| `fluid backflow stabilization` | fluid-FSI | `beta` (default 1) |  |
| `fluid tangential stabilization` | fluid-FSI | `beta` (default 1) |  |
| `fluid-FSI traction` | fluid-FSI | `shell_bottom` (default false) |  |
| `solute backflow stabilization` | fluid-solutes | `solute_id` (default -1) |  |
| `solute convective flow` | fluid-solutes | `solute_id` (default -1) |  |
| `solute flux` | fluid-solutes | `flux` (n/L^2.t); `solute_id` (default -1) |  |
| `solute natural flux` | fluid-solutes | `solute_id` (default -1); `update` (default false) |  |
| `matching_osm_coef` | multiphasic | `ambient_pressure` (default 0); `ambient_osmolarity` (default 0); `shell_bottom` (default false) |  |
| `sbm point source` | multiphasic | `sbm` (default -1); `rate` (default 0); `x` (default 0); `y` (default 0); `z` (default 0); `weigh_volume` (default true) |  |
| `solute point source` | multiphasic | `solute` (default -1); `rate` (default 0); `x` (default 0); `y` (default 0); `z` (default 0) |  |
| `fluid backflow stabilization` | multiphasic-FSI | `beta` (default 1) |  |
| `fluid pressure` | multiphasic-FSI | `pressure` (default 0) |  |
| `fluid tangential stabilization` | multiphasic-FSI | `beta` (default 1) |  |
| `multiphasic-FSI traction` | multiphasic-FSI | `shell_bottom` (default false) |  |
| `solute backflow stabilization` | multiphasic-FSI | `sol` (default -1) |  |
| `solute flux` | multiphasic-FSI | `flux`; `sol` (default -1) |  |
| `fluid tangential stabilization` | polar fluid | `beta` (default 1) |  |
| `polar fluid body moment` | polar fluid | `moment` (F/M) |  |
| `axial force` | solid | `scale` (default 1); `p` (default 0); `c`; `axis` |  |
| `bearing load` | solid | `scale` (default 1); `force`; `symmetric_stiffness` (default true); `linear` (default false); `shell_bottom` (default false); `profile` (default 0) |  |
| `body force` | solid | `force` (F/M) |  |
| `body force script` | solid | None | `script` (optional) |
| `centrifugal` | solid | `angular_speed` (r/t, default 0); `rotation_axis`; `rotation_center` (L) |  |
| `const` | solid | `x` (default 0); `y` (default 0); `z` (default 0) |  |
| `force` | solid | `scale` (default 1); `force` (F); `shell_bottom` (default false) |  |
| `ideal gas pressure` | solid | `P0` (P, default 0); `symmetric_stiffness` (default true); `shell_bottom` (default false) |  |
| `mass damping` | solid | `C` (default 0) |  |
| `moving frame` | solid | `wx` (r/t, default 0); `wy` (r/t, default 0); `wz` (r/t, default 0); `ax` (L/t^2, default 0); `ay` (L/t^2, default 0); `az` (L/t^2, default 0); `frame` (default 0); `wt` (r/t); `Wt` (r/t); `rt` (r) |  |
| `nodal_force` | solid | `relative` (default false); `value` (F); `shell_bottom` (default false) |  |
| `nodal_target_force` | solid | `scale` (default 1); `force` (F); `shell_bottom` (default false) |  |
| `non-const` | solid | `x`; `y`; `z` |  |
| `normal_traction` | solid | `traction` (P); `linear` (default false); `shell_bottom` (default false); `effective` (default false) |  |
| `pipette aspiration` | solid | `pressure` (P); `radius` (L, default 0); `center` (L); `normal` |  |
| `point` | solid | `a` (default not set); `b` (default not set); `rc`; `node` (default -1); `rigid` (default true) |  |
| `pressure` | solid | `pressure` (P); `symmetric_stiffness` (default true); `linear` (default false); `shell_bottom` (default false) |  |
| `pressure Robin BC` | solid | `spring_eps` (P/L); `dashpot_eps` (P.t/L); `shell_bottom` (default false) |  |
| `pressure script` | solid | None | `script` (optional) |
| `radial force` | solid | `p` (default 0); `c`; `sx` (default 1); `sy` (default 1); `sz` (default 1) |  |
| `rigid_axial_force` | solid | `rbA` (default -1); `rbB` (default -1); `ra`; `rb`; `force` (F, default 0); `relative` (default false) |  |
| `rigid_cable` | solid | `force` (default 0); `force_direction`; `relative` (default true) | `rigid_cable_point` |
| `rigid_follower_force` | solid | `rb` (default -1); `insertion`; `force`; `relative` (default false) |  |
| `rigid_follower_moment` | solid | `rb` (default -1); `moment` |  |
| `rigid_force` | solid | `rb` (default -1); `dof` (default 0); `value` (F, default 0); `load_type` (default 0); `relative` (default false) |  |
| `rigid_moment` | solid | `rb` (default -1); `dof` (default 0); `value` (F.L, default 0); `relative` (default false); `load_type` (default 0) |  |
| `surface attraction` | solid | `blt` (L, default 1); `bsf` (default 0); `search_tol` (default 0.01); `search_radius` (L, default 0) | `surface` (optional) |
| `traction` | solid | `scale` (default 1); `traction` (P); `shell_bottom` (default false); `linear` (default false) |  |
| `traction Robin BC` | solid | `spring_eps` (P/L); `dashpot_eps` (P.t/L); `shell_bottom` (default false) |  |
| `traction script` | solid | None | `script` (optional) |
| `fluid pressure` | solute | `pressure` (default 0) |  |
| `solute natural flux` | solute | `shell_bottom` (default false); `solute_id` (default -1); `update` (default false) |  |
| `soluteflux` | solute | `flux`; `linear` (default false); `shell_bottom` (default false); `solute_id` (default -1) |  |
| `constant fluid heat supply` | thermo-fluid | `r` (default 0) |  |
| `fluid heat flux` | thermo-fluid | `flux` |  |
| `fluid natural heat flux` | thermo-fluid | None |  |
| `temperature backflow stabilization` | thermo-fluid | None |  |

## Contact

22 features.

| Name in file | Module | Settings | Holds |
|---|---|---|---|
| `sliding-biphasic` | biphasic | `penalty_sf` (default 1); `max_penalty_sf` (default 0); `laugon` (default 0); `tolerance` (default 0.1); `gaptol` (L, default 0); `ptol` (default 0); `penalty` (default 1); `auto_penalty` (default false); `update_penalty` (default false); `two_pass` (default false); `knmult` (default 0); `search_tol` (default 0.01); `pressure_penalty` (default 1); `symmetric_stiffness` (default true); `search_radius` (L, default 1); `seg_up` (default 0); `minaug` (default 0); `maxaug` (default 10); `node_reloc` (default false); `fric_coeff` (default 0); `contact_frac` (default 0); `smooth_aug` (default false); `smooth_fls` (default false); `flip_primary` (default false); `flip_secondary` (default false); `shell_bottom_primary` (default false); `shell_bottom_secondary` (default false) |  |
| `sliding-biphasic-mixed` | biphasic | `penalty_sf` (default 1); `max_penalty_sf` (default 0); `laugon` (default 0); `tolerance` (default 0.1); `gaptol` (L, default 0); `ptol` (default 0); `penalty` (default 1); `auto_penalty` (default false); `update_penalty` (default false); `two_pass` (default false); `knmult` (default 0); `search_tol` (default 0.01); `pressure_penalty` (default 1); `symmetric_stiffness` (default true); `search_radius` (L, default 1); `seg_up` (default 0); `minaug` (default 0); `maxaug` (default 10); `node_reloc` (default false); `fric_coeff` (default 0); `contact_frac` (default 0); `smooth_aug` (default false); `smooth_fls` (default true); `flip_primary` (default false); `flip_secondary` (default false); `shell_bottom_primary` (default false); `shell_bottom_secondary` (default false) |  |
| `sliding2` | biphasic | `penalty_sf` (default 1); `max_penalty_sf` (default 0); `laugon` (default 0); `tolerance` (default 0.1); `gaptol` (L, default 0); `ptol` (default 0); `penalty` (default 1); `auto_penalty` (default false); `update_penalty` (default false); `two_pass` (default false); `knmult` (default 1); `search_tol` (default 0.01); `pressure_penalty` (default 1); `symmetric_stiffness` (default true); `search_radius` (L, default 1); `seg_up` (default 0); `minaug` (default 0); `maxaug` (default 10); `node_reloc` (default false); `smooth_aug` (default false); `dual_proj` (default true) |  |
| `tied-biphasic` | biphasic | `penalty_sf` (default 1); `max_penalty_sf` (default 0); `laugon` (default 0); `tolerance` (default 0.1); `gaptol` (default -1); `ptol` (default -1); `penalty` (default 1); `auto_penalty` (default false); `update_penalty` (default false); `two_pass` (default false); `knmult` (default 1); `search_tol` (default 0.01); `pressure_penalty` (default 1); `symmetric_stiffness` (default true); `search_radius` (default 1); `minaug` (default 0); `maxaug` (default 10) |  |
| `tied-fluid` | fluid | `penalty_sf` (default 1); `max_penalty_sf` (default 0); `laugon` (default 0); `tolerance` (default 0.1); `gaptol` (default -1); `ptol` (default -1); `penalty` (default 1); `auto_penalty` (default false); `two_pass` (default false); `search_tol` (default 0.01); `pressure_penalty` (default 1); `search_radius` (default 1); `minaug` (default 0); `maxaug` (default 10); `free_dofs` (default false) |  |
| `sliding-multiphasic` | multiphasic | `penalty_sf` (default 1); `max_penalty_sf` (default 0); `laugon` (default 0); `tolerance` (default 0.1); `gaptol` (L, default 0); `ptol` (default 0); `ctol` (default 0); `penalty` (default 1); `auto_penalty` (default false); `update_penalty` (default false); `two_pass` (default false); `knmult` (default 1); `search_tol` (default 0.01); `pressure_penalty` (default 1); `concentration_penalty` (default 1); `symmetric_stiffness` (default true); `search_radius` (L, default 1); `seg_up` (default 0); `node_reloc` (default false); `fric_coeff` (default 0); `contact_frac` (default 0); `smooth_aug` (default false); `smooth_fls` (default not set); `minaug` (default 0); `maxaug` (default 10); `ambient_pressure` (default 0) | `ambient_concentration` (optional) |
| `tied-multiphasic` | multiphasic | `penalty_sf` (default 1); `max_penalty_sf` (default 0); `laugon` (default 0); `tolerance` (default 0.1); `gaptol` (default 0); `ptol` (default 0); `ctol` (default 0); `penalty` (default 1); `auto_penalty` (default false); `update_penalty` (default false); `two_pass` (default false); `knmult` (default 1); `search_tol` (default 0.01); `pressure_penalty` (default 1); `concentration_penalty` (default 1); `symmetric_stiffness` (default true); `search_radius` (default 1); `minaug` (default 0); `maxaug` (default 10) |  |
| `contact potential` | solid | `penalty_sf` (default 1); `max_penalty_sf` (default 0); `laugon` (default 0); `kc` (default 0); `p` (default 4); `R_in` (default 1); `R_out` (default 2); `R0_min` (default 0); `w_tol` (default 0); `check_intersections` (default false); `integration_rule` (default 0); `exclude_neighbors` (default true) |  |
| `mortar-sliding` | solid | `penalty_sf` (default 1); `max_penalty_sf` (default 0); `tolerance` (default not set); `penalty` (default not set); `minaug` (default not set); `maxaug` (default not set) |  |
| `mortar-tied` | solid | `penalty_sf` (default 1); `max_penalty_sf` (default 0); `tolerance` (default not set); `penalty` (default not set); `minaug` (default not set); `maxaug` (default not set) |  |
| `periodic boundary` | solid | `penalty_sf` (default 1); `max_penalty_sf` (default 0); `laugon` (default 0); `tolerance` (default 0); `penalty` (default 0); `two_pass` (default false); `offset`; `minaug` (default 0) |  |
| `periodic boundary1O` | solid | `penalty_sf` (default 1); `max_penalty_sf` (default 0); `laugon` (default 0); `tolerance` (default 0); `penalty` (default 0); `two_pass` (default false); `offset`; `minaug` (default 0) |  |
| `periodic boundary2O` | solid | `penalty_sf` (default 1); `max_penalty_sf` (default 0); `laugon` (default 0); `tolerance` (default 0); `penalty` (default 0); `two_pass` (default false); `offset`; `minaug` (default 0) |  |
| `sliding-elastic` | solid | `penalty_sf` (default 1); `max_penalty_sf` (default 0); `laugon` (default 0); `tolerance` (default 0.1); `gaptol` (L, default 0); `penalty` (default 1); `auto_penalty` (default false); `update_penalty` (default false); `two_pass` (default false); `knmult` (default 0); `search_tol` (default 0.01); `symmetric_stiffness` (default true); `search_radius` (L, default 1); `seg_up` (default 0); `tension` (default false); `minaug` (default 0); `maxaug` (default 10); `node_reloc` (default false); `fric_coeff` (default 0); `smooth_aug` (default false); `flip_primary` (default false); `flip_secondary` (default false); `shell_bottom_primary` (default false); `shell_bottom_secondary` (default false); `offset` (L, default 0) |  |
| `sliding-facet-on-facet` | solid | `penalty_sf` (default 1); `max_penalty_sf` (default 0); `laugon` (default 0); `penalty` (default 1); `auto_penalty` (default false); `update_penalty` (default false); `tolerance` (default 0.01); `two_pass` (default false); `gaptol` (L, default 0); `minaug` (default 0); `maxaug` (default 10); `smooth_aug` (default false); `search_tol` (default 0.01); `search_radius` (L, default 0); `seg_up` (default 0); `node_reloc` (default false); `dxtol` (default 0); `fric_coeff` (default 0); `fric_penalty` (default 0); `knmult` (default 1) |  |
| `sliding-node-on-facet` | solid | `penalty_sf` (default 1); `max_penalty_sf` (default 0); `laugon` (default 0); `tolerance` (default not set); `penalty` (default not set); `auto_penalty` (default false); `two_pass` (default false); `gaptol` (default 0); `fric_coeff` (default 0); `fric_penalty` (default 0); `minaug` (default 0); `maxaug` (default 10); `search_tol` (default 0.01); `ktmult` (default 0); `knmult` (default 1); `node_reloc` (default false); `seg_up` (default 0); `search_radius` (default 0); `update_penalty` (default false) |  |
| `sticky` | solid | `penalty_sf` (default 1); `max_penalty_sf` (default 0); `laugon` (default 0); `tolerance` (default 0.01); `penalty` (default 1); `minaug` (default 0); `maxaug` (default 10); `search_tolerance` (default 0.0001); `max_traction` (default 0); `snap_tol` (default 0); `flip_secondary` (default false); `gap_offset` (default 0) |  |
| `surface constraint` | solid | `penalty_sf` (default 1); `max_penalty_sf` (default 0); `laugon` (default 0); `tolerance` (default 0); `penalty` (default 0); `two_pass` (default false) |  |
| `tied-elastic` | solid | `penalty_sf` (default 1); `max_penalty_sf` (default 0); `laugon` (default 0); `tolerance` (default 0.1); `gaptol` (default -1); `penalty` (default 1); `auto_penalty` (default false); `update_penalty` (default false); `two_pass` (default false); `knmult` (default 1); `search_tol` (default 0.01); `symmetric_stiffness` (default true); `search_radius` (default 1); `minaug` (default 0); `maxaug` (default 10); `flip_primary` (default false); `flip_secondary` (default false) |  |
| `tied-facet-on-facet` | solid | `penalty_sf` (default 1); `max_penalty_sf` (default 0); `laugon` (default 0); `tolerance` (default 0.01); `penalty` (default 1); `minaug` (default 0); `maxaug` (default 10); `search_tolerance` (default 0.0001); `gap_offset` (default false) |  |
| `tied-node-on-facet` | solid | `penalty_sf` (default 1); `max_penalty_sf` (default 0); `laugon` (default 0); `tolerance` (default 0.01); `penalty` (default 1); `minaug` (default 0); `maxaug` (default 10); `search_tolerance` (default 0.0001); `offset_shells` (default false); `max_distance` (default 0); `special` (default true); `node_reloc` (default false) |  |
| `sliding-biphasic-solute` | solute | `penalty_sf` (default 1); `max_penalty_sf` (default 0); `laugon` (default 0); `tolerance` (default 0.1); `gaptol` (L, default 0); `ptol` (default 0); `ctol` (default 0); `penalty` (default 1); `auto_penalty` (default false); `update_penalty` (default false); `two_pass` (default false); `knmult` (default 1); `search_tol` (default 0.01); `pressure_penalty` (default 1); `concentration_penalty` (default 1); `symmetric_stiffness` (default true); `search_radius` (L, default 1); `seg_up` (default 0); `minaug` (default 0); `maxaug` (default 10); `node_reloc` (default false); `smooth_aug` (default false); `ambient_pressure` (default 0); `ambient_concentration` (default 0) |  |

## Joints and constraints

34 features.

| Name in file | Module | Settings | Holds |
|---|---|---|---|
| `linear constraint` | core | `laugon` (default 1); `tol` (default 0.1); `penalty` (default 1); `rhs` (default 0); `minaug` (default 0); `maxaug` (default 50) | `linear_constraint` |
| `frictionless fluid wall` | fluid | `laugon` (default 1); `tol` (default 0.1); `penalty` (default 1); `rhs` (default 0); `minaug` (default 0); `maxaug` (default 50) |  |
| `normal fluid flow` | fluid | `laugon` (default 1); `tol` (default 0.1); `penalty` (default 1); `rhs` (default 0); `minaug` (default 0); `maxaug` (default 50) |  |
| `uniform fluid flow` | fluid | `laugon` (default 1); `tol` (default 0.1); `penalty` (default 1); `minaug` (default 0); `maxaug` (default 50) |  |
| `2O microfluc` | solid | `laugon` (default false); `augtol` (default 0); `penalty` (default 0) |  |
| `azimuth constraint` | solid | `laugon` (default 0); `augtol` (default 0.1); `penalty` (default 0); `minaug` (default 0); `maxaug` (default 0) |  |
| `discrete contact` | solid | `laugon` (default false); `altol` (default 0.01, ≥ 0); `gaptol` (default 0, ≥ 0); `penalty` (default 1, ≥ 0); `minaug` (default 0); `maxaug` (default 100); `segup` (default 0) |  |
| `discrete contact2` | solid | None |  |
| `edge-to-surface contact potential` | solid | `kc` (default 0); `p` (default 4); `R_in` (default 1); `R_out` (default 2); `R0_min` (default 0); `w_tol` (default 0) | `edgelist` (optional) |
| `edge-to-surface sliding contact` | solid | `tolerance` (default 0.1); `penalty` (default 1); `minaug` (default 0); `maxaug` (default 0); `search_tol` (default 0.01); `seg_up` (default 0); `search_radius` (default 0) | `edgelist` (optional) |
| `fixed normal displacement` | solid | `laugon` (default 1); `tol` (default 0.1); `penalty` (default 1); `rhs` (default 0); `minaug` (default 0); `maxaug` (default 50); `shell_bottom` (default false) |  |
| `generic rigid joint` | solid | `body_a` (default not set); `body_b` (default not set); `laugon` (default 0); `penalty` (default 1); `tolerance` (default 0); `joint`; `prescribe_x` (default 0); `prescribe_y` (default 0); `prescribe_z` (default 0); `prescribe_Rx` (default 0); `prescribe_Ry` (default 0); `prescribe_Rz` (default 0); `symmetric_stiffness` (default false) |  |
| `in-situ stretch` | solid | `update` (default true); `tolerance` (default 0); `min_iters` (default 0); `max_iters` (default -1); `max_stretch` (default 0); `isochoric` (default true) |  |
| `node distance` | solid | `laugon` (default false); `augtol` (default 0.01); `penalty` (default 0); `node`; `minaug` (default 0); `maxaug` (default 10); `target` (default 0); `relative` (default true) |  |
| `node-on-node` | solid | `a` (default -1); `b` (default -1) |  |
| `point` | solid | `penalty` (default 0); `node` (default -1) |  |
| `prestrain` | solid | `update` (default true); `tolerance` (default 0); `min_iters` (default 0); `max_iters` (default -1) |  |
| `rigid angular damper` | solid | `body_a` (default not set); `body_b` (default not set); `c` (default 0) |  |
| `rigid contractile force` | solid | `body_a` (default not set); `body_b` (default not set); `f0` (default 0); `insertion_a`; `insertion_b` |  |
| `rigid cylindrical joint` | solid | `body_a` (default not set); `body_b` (default not set); `laugon` (default 1); `tolerance` (default 0); `gaptol` (default 0); `angtol` (default 0); `force_penalty` (default 1); `moment_penalty` (default 1); `joint_origin`; `joint_axis`; `transverse_axis`; `minaug` (default 0); `maxaug` (default 10); `prescribed_translation` (default false); `translation` (default 0); `force` (default 0); `prescribed_rotation` (default false); `rotation` (default 0); `moment` (default 0); `auto_penalty` (default false) |  |
| `rigid damper` | solid | `body_a` (default not set); `body_b` (default not set); `c` (default 1); `insertion_a`; `insertion_b` |  |
| `rigid joint` | solid | `body_a` (default not set); `body_b` (default not set); `laugon` (default 1); `tolerance` (default 0.01); `penalty` (default 0); `joint` |  |
| `rigid lock` | solid | `body_a` (default not set); `body_b` (default not set); `laugon` (default 1); `tolerance` (default 0); `gaptol` (default 0); `angtol` (default 0); `force_penalty` (default 1); `moment_penalty` (default 1); `joint_origin`; `first_axis`; `second_axis`; `minaug` (default 0); `maxaug` (default 10); `auto_penalty` (default false) |  |
| `rigid planar joint` | solid | `body_a` (default not set); `body_b` (default not set); `laugon` (default 1); `tolerance` (default 0); `gaptol` (default 0); `angtol` (default 0); `force_penalty` (default 1); `moment_penalty` (default 1); `joint_origin`; `rotation_axis`; `translation_axis_1`; `minaug` (default 0); `maxaug` (default 10); `prescribed_rotation` (default false); `rotation` (default 0); `prescribed_translation_1` (default false); `translation_1` (default 0); `prescribed_translation_2` (default false); `translation_2` (default 0); `auto_penalty` (default false) |  |
| `rigid prismatic joint` | solid | `body_a` (default not set); `body_b` (default not set); `laugon` (default 1); `tolerance` (default 0); `gaptol` (default 0); `angtol` (default 0); `force_penalty` (default 1); `moment_penalty` (default 1); `force_damping` (default 0); `moment_damping` (default 0); `joint_origin`; `translation_axis`; `transverse_axis`; `minaug` (default 0); `maxaug` (default 10); `prescribed_translation` (default false); `translation` (default 0); `force` (default 0); `auto_penalty` (default false) |  |
| `rigid revolute joint` | solid | `body_a` (default not set); `body_b` (default not set); `laugon` (default 1); `tolerance` (default 0); `gaptol` (default 0); `angtol` (default 0); `force_penalty` (default 1); `moment_penalty` (default 1); `force_damping` (default 0); `moment_damping` (default 0); `joint_origin`; `rotation_axis`; `transverse_axis`; `minaug` (default 0); `maxaug` (default 10); `prescribed_rotation` (default false); `rotation` (default 0); `moment` (default 0); `auto_penalty` (default false); `torsion_stiffness` (default 0) |  |
| `rigid spherical joint` | solid | `body_a` (default not set); `body_b` (default not set); `laugon` (default 1); `tolerance` (default 0); `gaptol` (default 0); `angtol` (default 0); `force_penalty` (default 1); `moment_penalty` (default 1); `joint_origin`; `minaug` (default 0); `maxaug` (default 10); `prescribed_rotation` (default false); `rotation_x` (default 0); `rotation_y` (default 0); `rotation_z` (default 0); `moment_x` (default 0); `moment_y` (default 0); `moment_z` (default 0); `auto_penalty` (default false) |  |
| `rigid spring` | solid | `body_a` (default not set); `body_b` (default not set); `k` (default 1); `insertion_a`; `insertion_b`; `free_length` (default 0) |  |
| `rigid_wall` | solid | `laugon` (default 0); `tolerance` (default 0); `penalty` (default 0); `offset` (default 0); `plane` |  |
| `slide-line` | solid | `laugon` (default 0); `tolerance` (default not set); `penalty` (default not set); `gaptol` (default 0); `minaug` (default 0); `maxaug` (default 10); `seg_up` (default 0) | `primary` (optional), `secondary` (optional) |
| `symmetry plane` | solid | `laugon` (default 1); `tol` (default 0.1); `penalty` (default 1); `rhs` (default 0); `minaug` (default 0); `maxaug` (default 50) |  |
| `tied-line` | solid | `laugon` (default 0); `tolerance` (default 0.01); `penalty` (default 1); `minaug` (default 0); `maxaug` (default 10); `max_distance` (default 0) | `primary` (optional), `secondary` (optional) |
| `volume` | solid | `laugon` (default false); `augtol` (default 0); `penalty` (default 0) |  |
| `fluid pressure constraint` | thermo-fluid | `pressure` (P); `laugon` (default 0); `tol` (default 0.1); `penalty` (default 1); `minaug` (default 0); `maxaug` (default 10) |  |

## Curves and controllers

5 features.

| Name in file | Module | Settings | Holds |
|---|---|---|---|
| `PID` | core | `var`; `target` (default not set); `Kp` (default not set); `Ki` (default not set); `Kd` (default not set) |  |
| `load controller script` | core | None | `script` (optional) |
| `loadcurve` | core | `interpolate` (default 0); `extend` (default 0); `points` |  |
| `math` | core | `var`; `math` |  |
| `math-interval` | core | `interval`; `left_extend` (default 1); `right_extend` (default 1); `var`; `math` |  |

