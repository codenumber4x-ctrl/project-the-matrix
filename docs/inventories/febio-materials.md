# FEBio materials

This page is produced from FEBio 4.13 itself, by asking it for every registered feature. Do not edit it by
hand. Units are FEBio's own symbols: `M` mass, `L` length, `t` time, `T` temperature, `P` pressure, `F` force,
`n` amount, `d` degrees, `r` radians. "Default not set" means FEBio leaves the value undefined, so our adapter must
always write it. "Holds" lists other features that go inside this one.

## Materials

159 features.

| Name in file | Module | Settings | Holds |
|---|---|---|---|
| `biphasic` | biphasic | `phi0` (0 ≤ x ≤ 1); `fluid_density` (M/L^3, default 0, ≥ 0); `tau` (default 0, ≥ 0) | `solid`, `permeability`, `solvent_supply` (optional), `active_supply` (optional), `mat_axis` (optional) |
| `fluid` | fluid | `density` (M/L^3, default 0, ≥ 0); `k` (P, default 0, ≥ 0) | `viscous`, `elastic` (optional) |
| `biphasic-FSI` | fluid-FSI | `phi0` (0 ≤ x ≤ 1) | `solid`, `fluid`, `permeability`, `solvent_supply` (optional) |
| `fluid-FSI` | fluid-FSI | None | `solid`, `fluid` |
| `fluid-solutes` | fluid-solutes | `dms` (default false) | `fluid`, `osmotic_coefficient`, `solute` (optional), `reaction` (optional) |
| `solutes` | fluid-solutes | None | `solute` (optional), `osmotic_coefficient`, `reaction` (optional) |
| `multiphasic` | multiphasic | `phi0` (0 ≤ x ≤ 1); `fluid_density` (default 0, ≥ 0); `penalty` (default 1, ≥ 0); `fixed_charge_density` | `solid`, `permeability`, `osmotic_coefficient`, `solvent_supply` (optional), `solute` (optional), `solid_bound` (optional), `reaction` (optional), `membrane_reaction` (optional), `mat_axis` (optional) |
| `multiphasic-multigeneration` | multiphasic | `phi0` (0 ≤ x ≤ 1); `fluid_density` (default 0, ≥ 0); `penalty` (default 1, ≥ 0); `fixed_charge_density`; `gen_time` (default 0, > 0) | `solid`, `permeability`, `osmotic_coefficient`, `solvent_supply` (optional), `solute` (optional), `solid_bound` (optional), `reaction` (optional), `membrane_reaction` (optional), `mat_axis` (optional) |
| `spherical fiber distribution sbm` | multiphasic | `density` (M/L^3, ≥ 0); `alpha` (default 0, ≥ 0); `beta` (default not set, ≥ 2); `ksi0` (default not set, ≥ 0); `rho0` (default not set, ≥ 0); `gamma` (default not set, ≥ 0); `sbm` (default -1) | `mat_axis` (optional) |
| `multiphasic-FSI` | multiphasic-FSI | `phi0` (0 ≤ x ≤ 1); `penalty` (default 1, ≥ 0); `dms` (default true); `fixed_charge_density` | `solid`, `fluid`, `permeability`, `solvent_supply` (optional), `osmotic_coefficient`, `solute` (optional), `reaction` (optional) |
| `polar fluid` | polar fluid | `density` (M/L^3, default 0, ≥ 0); `k` (P, default 0, ≥ 0); `kg` (default 0, ≥ 0) | `viscous`, `polar`, `elastic` (optional) |
| `2D fiber neo-Hookean` | solid | `density` (M/L^3, ≥ 0); `E` (P); `v` (-1 ≤ x &lt; 0.5); `a`; `active_contraction` (P, default 0) | `mat_axis` (optional) |
| `2D trans iso Mooney-Rivlin` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `c1` (P, default 0, > 0); `c2` (P, default 0); `w`; `c3` (P, default not set); `c4` (default not set); `c5` (P, default not set); `lam_max` (default not set, ≥ 1); `a`; `active_contraction` (P, default 0) | `fiber` |
| `2D trans iso Veronda-Westmann` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `c1` (P, default not set, > 0); `c2` (P, default not set, > 0); `w`; `c3` (P, default not set); `c4` (default not set); `c5` (P, default not set); `lam_max` (default not set) | `mat_axis` (optional) |
| `Arruda-Boyce` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `mu` (P, > 0); `N` (default 1, > 0) |  |
| `Arruda-Boyce unconstrained` | solid | `density` (M/L^3, ≥ 0); `ksi` (> 0); `N` (default 100, > 0); `n_term` (default 30); `kappa` (> 0) |  |
| `Carreau-Yasuda viscous solid` | solid | `density` (M/L^3, ≥ 0); `mu0` (≥ 0); `mui` (≥ 0); `lambda` (≥ 0); `n` (≥ 0); `a` (≥ 2) |  |
| `Carter-Hayes` | solid | `density` (M/L^3, ≥ 0); `E0` (P, default 0, > 0); `rho0` (M/L^3, default 1, > 0); `gamma` (default 0, ≥ 0); `v` (default not set, -1 ≤ x &lt; 0.5); `sbm` (default -1) |  |
| `Carter-Hayes (old)` | solid | `density` (M/L^3, ≥ 0); `c` (default not set, > 0); `gamma` (default not set, ≥ 0); `v` (default not set, -1 ≤ x &lt; 0.5) |  |
| `Donnan equilibrium` | solid | `density` (M/L^3, ≥ 0); `phiw0` (default -1, 0 &lt; x ≤ 1); `phis0` (default -1); `cF0` (c); `bosm` (c, default not set, ≥ 0); `Phi` (default 1, ≥ 0) |  |
| `EFD Donnan equilibrium` | solid | `density` (M/L^3, ≥ 0); `phiw0` (default -1); `cF0` (c); `bosm` (c, default not set); `Phi` (default 1); `beta`; `ksi` (P) | `mat_axis` (optional) |
| `EFD Mooney-Rivlin` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `c1` (P); `c2` (P); `beta`; `ksi` (P) |  |
| `EFD Veronda-Westmann` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `c1` (P); `c2`; `beta`; `ksi` (P) |  |
| `EFD neo-Hookean` | solid | `density` (M/L^3, ≥ 0); `E` (P); `v`; `beta`; `ksi` (P) |  |
| `EFD neo-Hookean (new)` | solid | `density` (M/L^3, ≥ 0); `E` (P); `v`; `beta`; `ksi` (P) |  |
| `EFD uncoupled` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `beta` (≥ 2); `ksi` (P, ≥ 0) | `mat_axis` (optional) |
| `Fung orthotropic` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `E1` (P, default not set, > 0); `E2` (P, default not set, > 0); `E3` (P, default not set, > 0); `G12` (P, default not set, ≥ 0); `G23` (P, default not set, ≥ 0); `G31` (P, default not set, ≥ 0); `v12` (default not set); `v23` (default not set); `v31` (default not set); `c` (P, default not set, > 0) | `mat_axis` (optional) |
| `Fung-ortho-compressible` | solid | `density` (M/L^3, ≥ 0); `E1` (P, default not set, > 0); `E2` (P, default not set, > 0); `E3` (P, default not set, > 0); `G12` (P, default not set); `G23` (P, default not set); `G31` (P, default not set); `v12` (default not set); `v23` (default not set); `v31` (default not set); `c` (P, default not set, > 0); `k` (P, default not set, > 0) | `mat_axis` (optional) |
| `Gent` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `G` (P, default 0, > 0); `Jm` (default 0, > 0) |  |
| `HGO unconstrained` | solid | `density` (M/L^3, ≥ 0); `c` (P, ≥ 0); `k1` (P, ≥ 0); `k2` (≥ 0); `kappa` (0 ≤ x ≤ 0.333333); `gamma` (d); `k` (P, ≥ 0) | `mat_axis` (optional) |
| `HGO-coronary` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `rho` (default 0); `k1` (default 0); `k2` (default 1) | `fiber` |
| `Holmes-Mow` | solid | `density` (M/L^3, ≥ 0); `E` (P, default not set, > 0); `v` (default not set, -1 ≤ x &lt; 0.5); `beta` (default not set, ≥ 0) |  |
| `Holzapfel-Gasser-Ogden` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 3); `c` (P, ≥ 0); `k1` (P, ≥ 0); `k2` (≥ 0); `kappa` (0 ≤ x ≤ 0.333333); `gamma` (d) | `mat_axis` (optional) |
| `Mooney-Rivlin` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `c1` (P); `c2` (P) |  |
| `Mooney-Rivlin AD` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `c1` (P); `c2` (P) |  |
| `Mooney-Rivlin von Mises Fibers` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `c1` (default not set); `c2` (default not set); `c3`; `c4`; `c5`; `lam_max`; `kf` (default not set); `tp` (default not set); `gipt` (default not set); `vmc` (default not set); `var_n` (default not set) | `mat_axis` (optional) |
| `Newtonian viscous solid` | solid | `density` (M/L^3, ≥ 0); `kappa` (P.t, default 0, ≥ 0); `mu` (P.t, default 0, ≥ 0); `secant_tangent` (default false) |  |
| `Newtonian viscous solid uncoupled` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `kappa` (P, default 0, ≥ 0); `mu` (P, default 0, ≥ 0); `secant_tangent` (default false) |  |
| `Ogden` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `c1` (P); `c2` (P); `c3` (P); `c4` (P); `c5` (P); `c6` (P); `m1` (not 0); `m2` (not 0); `m3` (not 0); `m4` (not 0); `m5` (not 0); `m6` (not 0) |  |
| `Ogden unconstrained` | solid | `density` (M/L^3, ≥ 0); `cp` (P); `c1` (P); `c2` (P); `c3` (P); `c4` (P); `c5` (P); `c6` (P); `m1` (not 0); `m2` (not 0); `m3` (not 0); `m4` (not 0); `m5` (not 0); `m6` (not 0) |  |
| `PRLig` | solid | `density` (M/L^3, ≥ 0); `c1` (default not set); `c2` (default not set); `mu` (default not set); `v0` (default not set); `m` (default not set); `k` (default not set) | `mat_axis` (optional) |
| `Shenoy` | solid | `density` (M/L^3, ≥ 0); `mu` (default 0, ≥ 0); `k` (default 0, ≥ 0); `Ef` (default 0, ≥ 0); `lam_c` (default 1, ≥ 1); `lam_t` (default 0, not 0); `n` (default 5, ≥ 1); `m` (default 1, ≥ 1) |  |
| `St.Venant-Kirchhoff` | solid | `density` (M/L^3, ≥ 0); `E` (P, default 0, > 0); `v` (default 0, -1 ≤ x &lt; 0.5) |  |
| `TC nonlinear orthotropic` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `c1` (default 0); `c2` (default 0); `beta` (≥ 2); `ksi` (≥ 0) | `mat_axis` (optional) |
| `Veronda-Westmann` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `c1` (P, > 0); `c2` (> 0) |  |
| `Yeoh` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `c1` (P); `c2` (P); `c3` (P); `c4` (P); `c5` (P); `c6` (P) |  |
| `active fiber stress` | solid | `density` (M/L^3, ≥ 0); `smax` (P, default 0); `activation` (default 0) | `stl` (optional), `stv` (optional), `mat_axis` (optional) |
| `cell growth` | solid | `density` (M/L^3, ≥ 0); `phir` (default 0, > 0); `cr` (c, default 0, > 0); `ce` (c, default 0, > 0) |  |
| `compressible Gent` | solid | `density` (M/L^3, ≥ 0); `G` (P, default 0, > 0); `K` (P, default 0, > 0); `Jm` (default 0, > 0) |  |
| `continuous fiber distribution` | solid | `density` (M/L^3, ≥ 0) | `fibers`, `distribution`, `scheme`, `mat_axis` (optional) |
| `continuous fiber distribution uncoupled` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0) | `fibers`, `distribution`, `scheme`, `mat_axis` (optional) |
| `coupled Mooney-Rivlin` | solid | `density` (M/L^3, ≥ 0); `c1` (P, default not set, > 0); `c2` (P, default not set); `k` (P, default not set, > 0) |  |
| `coupled Veronda-Westmann` | solid | `density` (M/L^3, ≥ 0); `c1` (P, default not set, > 0); `c2` (default not set); `k` (P, default not set, > 0) |  |
| `coupled trans-iso Mooney-Rivlin` | solid | `density` (M/L^3, ≥ 0); `c1` (P, > 0); `c2` (P); `c3` (P); `c4`; `c5`; `lam_max` (≥ 1); `k` (> 0) | `fiber` |
| `coupled trans-iso Veronda-Westmann` | solid | `density` (M/L^3, ≥ 0); `c1` (P, default 0, > 0); `c2` (default 0); `c3` (P, default 0); `c4` (default 0); `c5` (P, default 0); `lambda` (default 1, ≥ 1); `k` (P, default 0, > 0) | `fiber` |
| `cubic CLE` | solid | `density` (M/L^3, ≥ 0); `lp1` (P, default not set); `lm1` (P, default not set); `l2` (P, default not set); `mu` (P, default not set, ≥ 0) | `mat_axis` (optional) |
| `damage Mooney-Rivlin` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `c1` (P, default 0, > 0); `c2` (P, default 0); `beta` (default 0.1); `smin` (default 0); `smax` (default 0.5) |  |
| `damage fiber exp-linear` | solid | `density` (M/L^3, ≥ 0); `t0` (default 1e+09, ≥ 0); `Dmax` (default 1, 0 ≤ x ≤ 1); `beta_s` (default 0, > 0); `gamma_max` (default 0, ≥ 0); `D2_a` (default 0); `D2_b` (default 0); `D2_c` (default 0); `D2_d` (default 0); `D3_inf` (default 0); `D3_g0` (default 0); `D3_rg` (default 1); `c3` (default 0, ≥ 0); `c4` (default 0, ≥ 0); `c5` (default 0, ≥ 0); `lambda` (default 0, > 0) | `fiber` |
| `damage fiber exponential` | solid | `density` (M/L^3, ≥ 0); `t0` (default 1e+09, ≥ 0); `Dmax` (default 1, 0 ≤ x ≤ 1); `beta_s` (default 0, > 0); `gamma_max` (default 0, ≥ 0); `D2_a` (default 0); `D2_b` (default 0); `D2_c` (default 0); `D2_d` (default 0); `D3_inf` (default 0); `D3_g0` (default 0); `D3_rg` (default 1); `k1` (default 0, ≥ 0); `k2` (default 0, > 0); `kappa` (default 0, 0 ≤ x ≤ 0.333333) | `fiber` |
| `damage fiber power` | solid | `density` (M/L^3, ≥ 0); `t0` (default 1e+09, ≥ 0); `Dmax` (default 1, 0 ≤ x ≤ 1); `beta_s` (default 0, > 0); `gamma_max` (default 0, ≥ 0); `D2_a` (default 0); `D2_b` (default 0); `D2_c` (default 0); `D2_d` (default 0); `D3_inf` (default 0); `D3_g0` (default 0); `D3_rg` (default 1); `a1` (default 0, ≥ 0); `a2` (default 0, > 1); `kappa` (default 0, 0 ≤ x ≤ 0.666667) | `fiber` |
| `damage neo-Hookean` | solid | `density` (M/L^3, ≥ 0); `E` (P, default 0, > 0); `v` (default 0, -1 ≤ x &lt; 0.5); `a` (default 0.014, ≥ 0); `b` (default 0.34, 0 ≤ x ≤ 1) |  |
| `damage trans iso Mooney-Rivlin` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `c1` (P, default not set, > 0); `c2` (P, default not set); `c3` (P, default not set); `c4` (default not set, > 0); `Mbeta` (default not set); `Msmin` (default not set); `Msmax` (default not set); `Fbeta` (default not set); `Fsmin` (default not set); `Fsmax` (default not set) | `mat_axis` (optional) |
| `elastic damage` | solid | `density` (M/L^3, ≥ 0) | `elastic`, `damage`, `criterion` |
| `elastic membrane` | solid | `E` (default not set, > 0); `v` (default not set, -1 ≤ x &lt; 0.5) |  |
| `ellipsoidal fiber distribution` | solid | `density` (M/L^3, ≥ 0); `beta` (≥ 2); `ksi` (P, ≥ 0) | `mat_axis` (optional) |
| `ellipsoidal fiber distribution (old)` | solid | `density` (M/L^3, ≥ 0); `beta` (≥ 2); `ksi` (P, ≥ 0) |  |
| `fiber neo-Hookean` | solid | `density` (M/L^3, ≥ 0); `E` (P, default not set, > 0); `v` (default not set, -1 ≤ x &lt; 0.5); `a`; `active_contraction` (P, default 0) | `mat_axis` (optional) |
| `fiber-CDF` | solid | `density` (M/L^3, ≥ 0); `E` (P, ≥ 0) | `fiber`, `cdf` |
| `fiber-CDF-uncoupled` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `E` (P, ≥ 0) | `fiber` (optional), `cdf` |
| `fiber-Kiousis-uncoupled` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `d1`; `d2`; `n` | `fiber` (optional) |
| `fiber-NH` | solid | `density` (M/L^3, ≥ 0); `mu` (P, default 0, ≥ 0) | `fiber` |
| `fiber-NH-uncoupled` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `mu` (P, default 0, ≥ 0) | `fiber` (optional) |
| `fiber-entropy-chain` | solid | `density` (M/L^3, ≥ 0); `N` (default 2, ≥ 0); `ksi` (P, ≥ 0); `mu` (P, ≥ 0); `n_term` (default 30) | `fiber` |
| `fiber-exp-linear` | solid | `density` (M/L^3, ≥ 0); `c3` (P, ≥ 0); `c4` (≥ 0); `c5` (P, ≥ 0); `lambda` (≥ 1) | `fiber` |
| `fiber-exp-pow` | solid | `density` (M/L^3, ≥ 0); `alpha` (≥ 0); `beta` (≥ 2); `ksi` (P, ≥ 0); `mu` (P, ≥ 0); `lam0` (≥ 1) | `fiber` |
| `fiber-exp-pow sbm` | solid | `density` (M/L^3, ≥ 0); `alpha` (≥ 0); `beta` (≥ 2); `ksi0` (P, ≥ 0); `rho0` (M/L^3, ≥ 0); `gamma` (≥ 0); `sbm` (default -1) | `fiber` |
| `fiber-exp-pow-linear` | solid | `density` (M/L^3, ≥ 0); `E` (≥ 0); `alpha` (≥ 0); `beta` (≥ 2); `lam0` (> 1) | `fiber` |
| `fiber-exp-pow-uncoupled` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `alpha` (default 0, ≥ 0); `beta` (default 2, ≥ 2); `ksi` (P, ≥ 0); `mu` (P, default 0, ≥ 0) | `fiber` (optional) |
| `fiber-exponential-power-law` | solid | `density` (M/L^3, ≥ 0); `alpha` (≥ 0); `beta` (≥ 2); `ksi` (P, ≥ 0); `mu` (P, ≥ 0); `lam0` (≥ 1) | `fiber` |
| `fiber-exponential-power-law-uncoupled` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `alpha` (default 0, ≥ 0); `beta` (default 2, ≥ 2); `ksi` (P, default 0); `mu` (default 0, ≥ 0) | `fiber` (optional) |
| `fiber-natural-NH` | solid | `density` (M/L^3, ≥ 0); `ksi` (≥ 0); `lam0` (≥ 1) | `fiber` |
| `fiber-pow` | solid | `density` (M/L^3, ≥ 0); `ksi` (P, > 0); `beta` (≥ 2); `tension_only` (default true) | `fiber` |
| `fiber-pow-linear` | solid | `density` (M/L^3, ≥ 0); `E` (P, > 0); `lam0` (> 1); `beta` (≥ 2); `tension_only` (default true) | `fiber` |
| `fiber-pow-linear sbm` | solid | `density` (M/L^3, ≥ 0); `E0` (P, ≥ 0); `lam0` (> 1); `beta` (≥ 2); `rho0` (M/L^3, ≥ 0); `gamma` (≥ 0); `sbm` (default -1) | `fiber` |
| `fiber-pow-linear-uncoupled` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `E` (P, > 0); `lam0` (> 1); `beta` (≥ 2) | `fiber` (optional) |
| `fiberODF` | solid | `density` (M/L^3, ≥ 0) | `fibers`, `fiber_odf`, `mat_axis` (optional) |
| `hyperelastic` | solid | `density` (M/L^3, ≥ 0); `W` (E) |  |
| `incomp neo-Hookean` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `G` (P, > 0) |  |
| `isotropic Hencky` | solid | `density` (M/L^3, ≥ 0); `E` (P, > 0); `v` (-1 ≤ x &lt; 0.5) |  |
| `isotropic Lee-Sacks` | solid | `density` (M/L^3, ≥ 0); `c0` (P, default 0); `c1` (P, default 0); `c2` (default 0); `k` (P, default 0); `tangent_scale` (default 1) |  |
| `isotropic elastic` | solid | `density` (M/L^3, ≥ 0); `E` (P, > 0); `v` (-1 ≤ x &lt; 0.5) |  |
| `kinematic growth` | solid | `density` (M/L^3, ≥ 0) | `elastic`, `growth` |
| `linear truss` | solid | `density` (> 0); `E` (P, > 0); `v` (default 0.5, -1 ≤ x ≤ 0.5) |  |
| `linear-beam` | solid | `density` (M/L^3, default 1, > 0); `E` (P, default 0); `G` (P, default 0); `A` (L^2, default 0); `A1` (L^2, default 0); `A2` (L^2, default 0); `I1` (default 0); `I2` (default 0) |  |
| `lung` | solid | `density` (M/L^3, ≥ 0); `E` (default not set, > 0); `v` (default not set, > 0); `c1` (default not set, > 0); `c3` (default not set, > 0); `d1` (default not set, > 0); `d3` (default not set, > 0) |  |
| `micro-material` | solid | `density` (M/L^3, ≥ 0); `RVE`; `bc_set`; `rve_type` (default 0); `scale` (default 1) | `probe` (optional) |
| `micro-material2O` | solid | `density` (M/L^3, ≥ 0); `beta` (default 10); `KDG1` (default true); `KDG2` (default true); `KDG3` (default true); `useJ0` (default true); `RVE`; `bc_set`; `rve_type` (default 0); `scale` (default 1) | `probe` (optional) |
| `mindlin elastic` | solid | `density` (M/L^3, ≥ 0); `beta` (default 10); `KDG1` (default true); `KDG2` (default true); `KDG3` (default true); `useJ0` (default true); `lam` (default 0); `mu` (default 0); `a1` (default 0); `a2` (default 0); `a3` (default 0); `a4` (default 0); `a5` (default 0) |  |
| `multigeneration` | solid | `density` (M/L^3, ≥ 0) | `generation` |
| `muscle material` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `g1` (P); `g2` (P); `g3` (P); `p1`; `p2`; `Lofl`; `smax` (P); `lam_max`; `activation` | `fiber` |
| `natural neo-Hookean` | solid | `density` (M/L^3, ≥ 0); `E` (P, ≥ 0); `v` (-1 ≤ x &lt; 0.5) |  |
| `neo-Hookean` | solid | `density` (M/L^3, ≥ 0); `E` (P, > 0); `v` (-1 ≤ x &lt; 0.5) |  |
| `neo-Hookean AD` | solid | `density` (M/L^3, ≥ 0); `E` (P, > 0); `v` (-1 ≤ x &lt; 0.5) |  |
| `neo-Hookean transiso` | solid | `density` (M/L^3, ≥ 0); `Ep` (default not set); `Ez` (default not set); `vz` (default not set); `vp` (default not set); `gz` (default not set) | `mat_axis` (optional) |
| `orthotropic CLE` | solid | `density` (M/L^3, ≥ 0); `lp11` (P, default not set); `lm11` (P, default not set); `lp22` (P, default not set); `lm22` (P, default not set); `lp33` (P, default not set); `lm33` (P, default not set); `l12` (P, default not set); `l23` (P, default not set); `l31` (P, default not set); `mu1` (P, default not set, ≥ 0); `mu2` (P, default not set, ≥ 0); `mu3` (P, default not set, ≥ 0) | `mat_axis` (optional) |
| `orthotropic elastic` | solid | `density` (M/L^3, ≥ 0); `E1` (P, > 0); `E2` (P, > 0); `E3` (P, > 0); `G12` (P, ≥ 0); `G23` (P, ≥ 0); `G31` (P, ≥ 0); `v12`; `v23`; `v31` | `mat_axis` (optional) |
| `osmotic virial expansion` | solid | `density` (M/L^3, ≥ 0); `phiw0` (default not set, 0 ≤ x ≤ 1); `cr` (default not set, ≥ 0); `c1` (default 0); `c2` (default 0); `c3` (default 0) |  |
| `perfect osmometer` | solid | `density` (M/L^3, ≥ 0); `phiw0` (default not set, 0 ≤ x ≤ 1); `iosm` (n/L^3, default not set, ≥ 0); `bosm` (n/L^3, default not set, ≥ 0) |  |
| `polynomial` | solid | `density` (M/L^3, ≥ 0); `c01`; `c02`; `c10`; `c11`; `c12`; `c20`; `c21`; `c22`; `D1` (default 0); `D2` (default 0) |  |
| `porous neo-Hookean` | solid | `density` (M/L^3, ≥ 0); `E` (P, > 0); `phi0` (0 ≤ x ≤ 1) |  |
| `prescribed fiber active contraction` | solid | `density` (M/L^3, ≥ 0); `T0` | `fiber` |
| `prescribed isotropic active contraction` | solid | `density` (M/L^3, ≥ 0); `T0` |  |
| `prescribed trans iso active contraction` | solid | `density` (M/L^3, ≥ 0); `T0` | `mat_axis` (optional) |
| `prescribed uniaxial active contraction` | solid | `density` (M/L^3, ≥ 0); `T0` | `mat_axis` (optional) |
| `prestrain elastic` | solid | `density` (M/L^3, ≥ 0) | `elastic`, `prestrain` (optional) |
| `reactive fatigue` | solid | `density` (M/L^3, ≥ 0); `k0` (≥ 0); `beta` (≥ 0) | `elastic`, `elastic_damage`, `fatigue_damage`, `elastic_criterion`, `fatigue_criterion` |
| `reactive plastic damage` | solid | `density` (M/L^3, ≥ 0); `isochoric` (default true); `rtol` (default 0.0001, ≥ 0); `secant_tangent` (default true) | `elastic`, `yield_criterion`, `flow_curve`, `plastic_damage` (optional), `plastic_damage_criterion` (optional), `elastic_damage` (optional), `elastic_damage_criterion` (optional) |
| `reactive plasticity` | solid | `density` (M/L^3, ≥ 0); `isochoric` (default true); `rtol` (default 0.0001, ≥ 0); `secant_tangent` (default true) | `elastic`, `yield_criterion`, `flow_curve` |
| `reactive viscoelastic` | solid | `density` (M/L^3, ≥ 0); `wmin` (default 0, 0 ≤ x ≤ 1); `kinetics` (default 1); `trigger` (default 0); `emin` (default 0, ≥ 0) | `elastic`, `bond`, `relaxation`, `recruitment` (optional) |
| `reactive viscoelastic damage` | solid | `density` (M/L^3, ≥ 0) | `viscoelastic`, `damage`, `criterion` |
| `reactive viscoelastic fatigue` | solid | `density` (M/L^3, ≥ 0) | `viscoelastic` |
| `remodeling solid` | solid | `density` (M/L^3, ≥ 0); `min_density` (M/L^3, default not set); `max_density` (M/L^3, default not set) | `solid`, `supply` |
| `rigid body` | solid | `density` (M/L^3, ≥ 0); `E` (default 1, ≥ 0); `v` (default 0, -1 ≤ x &lt; 0.5); `override_com` (default false); `center_of_mass` |  |
| `scaled elastic` | solid | `density` (M/L^3, ≥ 0); `scale` (0 ≤ x ≤ 1) | `solid` |
| `scaled uncoupled` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `scale` (0 ≤ x ≤ 1) | `solid` |
| `solid mixture` | solid | `density` (M/L^3, ≥ 0) | `solid`, `mat_axis` (optional) |
| `spherical fiber distribution` | solid | `density` (M/L^3, ≥ 0); `alpha` (≥ 0); `beta` (≥ 2); `ksi` (≥ 0) | `mat_axis` (optional) |
| `tendon material` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `g1` (P); `g2` (P); `l1` (P); `l2`; `lam_max` | `fiber` |
| `trace-free neo-Hookean` | solid | `density` (M/L^3, ≥ 0); `mu` (> 0) |  |
| `trans iso MR-Estrada` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `c1`; `c2`; `c3`; `c4`; `c5`; `lam_max` | `fiber`, `active_contraction` (optional) |
| `trans iso Mooney-Rivlin` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `c1` (P); `c2` (P); `c3` (P); `c4`; `c5` (P); `lam_max` | `fiber`, `active_contraction` (optional) |
| `trans iso Veronda-Westmann` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `c1` (P); `c2`; `c3` (P); `c4`; `c5` (P); `lam_max` | `fiber`, `active_contraction` (optional) |
| `trans-iso hyperelastic` | solid | `density` (M/L^3, ≥ 0); `W` | `fiber` |
| `uncoupled Holmes-Mow` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `mu` (default not set, > 0); `beta` (default not set, ≥ 0) |  |
| `uncoupled active contraction` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `Tmax` (default not set); `ca0` (default not set); `camax` (default not set); `beta` (default not set); `l0` (default not set); `refl` (default not set) | `mat_axis` (optional) |
| `uncoupled active fiber stress` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `smax` (P, default 0); `activation` (default 0) | `stl` (optional), `stv` (optional), `mat_axis` (optional) |
| `uncoupled elastic damage` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0) | `elastic`, `damage`, `criterion` |
| `uncoupled fiber-entropy-chain` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `N` (default 2, ≥ 0); `ksi` (≥ 0); `n_term` (default 30) | `fiber` (optional) |
| `uncoupled fiber-exp-linear` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `c3` (≥ 0); `c4` (≥ 0); `c5` (≥ 0); `lambda` (≥ 1) | `fiber` (optional) |
| `uncoupled hyperelastic` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `W` (E); `print_derivs` (default false) |  |
| `uncoupled isotropic Lee-Sacks` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `c0` (P, default 0); `c1` (P, default 0); `c2` (default 0); `tangent_scale` (default 1) |  |
| `uncoupled prescribed fiber active contraction` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `T0`; `fiber` |  |
| `uncoupled prescribed isotropic active contraction` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `T0` |  |
| `uncoupled prescribed trans iso active contraction` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `T0` | `mat_axis` (optional) |
| `uncoupled prescribed uniaxial active contraction` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `T0` | `mat_axis` (optional) |
| `uncoupled prestrain elastic` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0) | `elastic`, `prestrain` (optional) |
| `uncoupled reactive fatigue` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `k0` (≥ 0); `beta` (≥ 0) | `elastic`, `elastic_damage`, `fatigue_damage`, `elastic_criterion`, `fatigue_criterion` |
| `uncoupled reactive viscoelastic` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `wmin` (default 0, 0 ≤ x ≤ 1); `kinetics` (default 1); `trigger` (default 0); `emin` (default 0, ≥ 0) | `elastic`, `bond`, `relaxation`, `recruitment` (optional) |
| `uncoupled solid mixture` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0) | `solid`, `mat_axis` (optional) |
| `uncoupled trans-iso hyperelastic` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `W`; `print_derivs` (default false) | `fiber` |
| `uncoupled viscoelastic` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `t1` (t, default 1); `t2` (t, default 1); `t3` (t, default 1); `t4` (t, default 1); `t5` (t, default 1); `t6` (t, default 1); `g0` (default 1); `g1` (default 0); `g2` (default 0); `g3` (default 0); `g4` (default 0); `g5` (default 0); `g6` (default 0) | `elastic` |
| `uncoupled viscoelastic damage` | solid | `density` (M/L^3, ≥ 0); `k` (P, default 0, ≥ 0); `pressure_model` (default 0); `t1` (t, default 1); `t2` (t, default 1); `t3` (t, default 1); `t4` (t, default 1); `t5` (t, default 1); `t6` (t, default 1); `g0` (default 1); `g1` (default 0); `g2` (default 0); `g3` (default 0); `g4` (default 0); `g5` (default 0); `g6` (default 0) | `elastic` |
| `viscoelastic` | solid | `density` (M/L^3, ≥ 0); `t1` (t, default 1); `t2` (t, default 1); `t3` (t, default 1); `t4` (t, default 1); `t5` (t, default 1); `t6` (t, default 1); `g0`; `g1` (default 0); `g2` (default 0); `g3` (default 0); `g4` (default 0); `g5` (default 0); `g6` (default 0) | `elastic` |
| `viscoelastic damage` | solid | `density` (M/L^3, ≥ 0); `t1` (t, default 1); `t2` (t, default 1); `t3` (t, default 1); `t4` (t, default 1); `t5` (t, default 1); `t6` (t, default 1); `g0` (default 1); `g1` (default 0); `g2` (default 0); `g3` (default 0); `g4` (default 0); `g5` (default 0); `g6` (default 0) | `elastic` |
| `von-Mises plasticity` | solid | `density` (M/L^3, ≥ 0); `E` (default 0, > 0); `v` (default 0, -1 ≤ x &lt; 0.5); `Y` (default 0, > 0); `H` (default 0, ≥ 0) |  |
| `wrinkle Ogden` | solid | `mu` (default 0, > 0); `alpha` (default 0, ≥ 2); `wrinkle` (default true); `prestretch` |  |
| `biphasic-solute` | solute | `phi0` (0 ≤ x ≤ 1); `fluid_density` (default 0, ≥ 0) | `solid`, `permeability`, `osmotic_coefficient`, `solute`, `mat_axis` (optional) |
| `triphasic` | solute | `phi0` (0 ≤ x ≤ 1); `fluid_density` (default 0, ≥ 0); `penalty` (default 1, ≥ 0); `fixed_charge_density` | `solid`, `permeability`, `osmotic_coefficient`, `solute`, `mat_axis` (optional) |
| `thermo-fluid` | thermo-fluid | `density` (M/L^3, default 0, ≥ 0) | `viscous`, `elastic`, `conduct` |

## Parts of materials: fibres, active force, damage, growth, flow

153 features.

| Name in file | Module | Settings | Holds |
|---|---|---|---|
| `Starling` | biphasic | `kp` (L^2/F.t); `pv` (P) |  |
| `active-const-supply` | biphasic | `supply` (default 0) |  |
| `perm-Holmes-Mow` | biphasic | `perm` (L^4/F.t, ≥ 0); `M` (default 0, ≥ 0); `alpha` (default 0, ≥ 0) |  |
| `perm-const-iso` | biphasic | `perm` (L^4/F.t, ≥ 0) |  |
| `perm-exp-iso` | biphasic | `perm` (L^4/F.t, default 1, ≥ 0); `M` (default 0, ≥ 0) |  |
| `perm-ref-iso` | biphasic | `perm0` (L^4/F.t, ≥ 0); `perm1` (L^4/F.t, ≥ 0); `perm2` (L^4/F.t, ≥ 0); `M` (default 0, ≥ 0); `alpha` (default 0, ≥ 0) |  |
| `perm-ref-ortho` | biphasic | `perm0` (L^4/F.t, ≥ 0); `M0` (≥ 0); `alpha0` (≥ 0); `perm1` (L^4/F.t); `perm2` (L^4/F.t); `M`; `alpha` |  |
| `perm-ref-trans-iso` | biphasic | `perm0` (L^4/F.t, default 1, ≥ 0); `perm1T` (L^4/F.t, default 0, ≥ 0); `perm1A` (L^4/F.t, default 0, ≥ 0); `perm2T` (L^4/F.t, default 0, ≥ 0); `perm2A` (L^4/F.t, default 0, ≥ 0); `M0` (default 0, ≥ 0); `MT` (default 0, ≥ 0); `MA` (default 0, ≥ 0); `alpha0` (default 0, ≥ 0); `alphaT` (default 0, ≥ 0); `alphaA` (default 0, ≥ 0) |  |
| `Bingham` | fluid | `mu` (default 0, ≥ 0); `tauy` (default 0, ≥ 0); `n` (default 1, ≥ 0) |  |
| `Carreau` | fluid | `mu0` (P.t, default 0, ≥ 0); `mui` (P.t, default 0, ≥ 0); `lambda` (t, default 0, ≥ 0); `n` (default 1, ≥ 0) |  |
| `Carreau-Yasuda` | fluid | `mu0` (P.t, default 0, ≥ 0); `mui` (P.t, default 0, ≥ 0); `lambda` (t, default 0, ≥ 0); `n` (default 1, ≥ 0); `a` (default 2, ≥ 0) |  |
| `Cross` | fluid | `mu0` (P.t, default 0, ≥ 0); `mui` (P.t, default 0, ≥ 0); `lambda` (t, default 0, ≥ 0); `m` (default 2, ≥ 2) |  |
| `Newtonian fluid` | fluid | `kappa` (P.t, default 0, ≥ 0); `mu` (P.t, default 0, ≥ 0) |  |
| `Powell-Eyring` | fluid | `mu0` (P.t, default 0, ≥ 0); `mui` (P.t, default 0, ≥ 0); `lambda` (t, default 0, ≥ 0) |  |
| `Quemada` | fluid | `mu0` (P.t, default 0, ≥ 0); `H` (default 0, ≥ 0); `k0` (default 0, ≥ 0); `kinf` (default 0, ≥ 0); `gc` (1/t, default 1, > 0) |  |
| `ideal gas isentropic` | fluid | `gamma` (default 0, > 0); `M` (M/n, default 0, > 0); `cv0` (E/M.T, default 0, > 0) |  |
| `linear` | fluid | None |  |
| `log-nonlinear` | fluid | None |  |
| `nonlinear` | fluid | None |  |
| `Starling` | fluid-FSI | `kp`; `pv` (P) |  |
| `Huiskes reaction rate` | multiphasic | `B`; `psi0` (E/M, ≥ 0); `D` (L, default 0, ≥ 0) |  |
| `Michaelis-Menten` | multiphasic | `override_vbar` (default false); `Vbar` (default 0); `Km` (default 0); `c0` (default 0) | `vR` (optional), `vP` (optional), `forward_rate` (optional) |
| `Nims reaction rate` | multiphasic | `sol` (default -1); `k0`; `kc`; `kr`; `cc` (> 0); `cr` (> 0); `trel` (≥ 0) |  |
| `Ruberti reaction rate` | multiphasic | `kd`; `sigma` (≥ 0) |  |
| `concentration-independent` | multiphasic | `override_vbar` (default false); `Vbar` (default 0) | `vR` (optional), `vP` (optional), `forward_rate` (optional) |
| `constant reaction rate` | multiphasic | `k` (≥ 0) |  |
| `exp-sed reaction rate` | multiphasic | `B`; `Psi0` (not 0) |  |
| `mass-action-forward` | multiphasic | `override_vbar` (default false); `Vbar` (default 0) | `forward_rate` (optional), `vR` (optional), `vP` (optional) |
| `mass-action-forward-effective` | multiphasic | `override_vbar` (default false); `Vbar` (default 0) | `vR` (optional), `vP` (optional), `forward_rate` (optional) |
| `mass-action-reversible` | multiphasic | `override_vbar` (default false); `Vbar` (default 0) | `vR` (optional), `vP` (optional), `forward_rate` (optional), `reverse_rate` (optional) |
| `mass-action-reversible-effective` | multiphasic | `override_vbar` (default false); `Vbar` (default 0) | `vR` (optional), `vP` (optional), `forward_rate` (optional), `reverse_rate` (optional) |
| `membrane constant reaction rate` | multiphasic | `k` (default 0, ≥ 0) |  |
| `membrane ion channel reaction rate` | multiphasic | `g` (default 0, ≥ 0); `sol` (default -1); `sbm` (default -1) |  |
| `membrane voltage-gated reaction rate` | multiphasic | `a` (default 0, ≥ 0); `b` (default 0, ≥ 0); `c` (default 0, ≥ 0); `d` (default 0, ≥ 0); `sol` (default -1) |  |
| `membrane-mass-action-forward` | multiphasic | `override_vbar` (default false); `Vbar` (default 0) | `forward_rate` (optional), `vR` (optional), `vP` (optional), `vRi` (optional), `vPi` (optional), `vRe` (optional), `vPe` (optional) |
| `membrane-mass-action-reversible` | multiphasic | `override_vbar` (default false); `Vbar` (default 0) | `vR` (optional), `vP` (optional), `vRi` (optional), `vPi` (optional), `vRe` (optional), `vPe` (optional), `forward_rate` (optional), `reverse_rate` (optional) |
| `solid_bound` | multiphasic | `sbm` (default -1); `rho0` (M/L^3); `rhomin` (M/L^3, default 0); `rhomax` (M/L^3, default 0) |  |
| `solute-as-sbm reaction rate` | multiphasic | `k0` |  |
| `vP` | multiphasic | `species` (default -1); `sol` (default -1); `sbm` (default -1); `vP` (default 0) |  |
| `vPe` | multiphasic | `species` (default -1); `sol` (default -1); `sbm` (default -1); `vPe` (default 0) |  |
| `vPi` | multiphasic | `species` (default -1); `sol` (default -1); `sbm` (default -1); `vPi` (default 0) |  |
| `vR` | multiphasic | `species` (default -1); `sol` (default -1); `sbm` (default -1); `vR` (default 0) |  |
| `vRe` | multiphasic | `species` (default -1); `sol` (default -1); `sbm` (default -1); `vRe` (default 0) |  |
| `vRi` | multiphasic | `species` (default -1); `sol` (default -1); `sbm` (default -1); `vRi` (default 0) |  |
| `polar linear` | polar fluid | `tau` (default 0, ≥ 0); `alpha` (default 0); `beta` (default 0, ≥ 0); `gamma` (default 0, ≥ 0) |  |
| `CDF Simo` | solid | `Dmax` (default 1, 0 ≤ x ≤ 1); `a` (> 0); `b` (0 ≤ x ≤ 1) |  |
| `CDF Weibull` | solid | `Dmax` (default 1, 0 ≤ x ≤ 1); `alpha` (≥ 0); `mu` (≥ 0); `ploc` |  |
| `CDF gamma` | solid | `Dmax` (default 1, 0 ≤ x ≤ 1); `alpha` (> 0); `mu` (≥ 0) |  |
| `CDF log-normal` | solid | `Dmax` (default 1, 0 ≤ x ≤ 1); `mu` (> 0); `sigma` (> 0) |  |
| `CDF quintic` | solid | `Dmax` (default 1, 0 ≤ x ≤ 1); `mumin` (≥ 0); `mumax` |  |
| `CDF step` | solid | `Dmax` (default 1, 0 ≤ x ≤ 1); `mu` (≥ 0) |  |
| `CDF user` | solid | `Dmax` (default 1, 0 ≤ x ≤ 1) | `cdf` |
| `DC Deshpande-Fleck` | solid | `beta` |  |
| `DC Drucker shear stress` | solid | `c` (-3.375 ≤ x ≤ 2.25) |  |
| `DC Drucker-Prager` | solid | `b` |  |
| `DC Simo` | solid | None |  |
| `DC max normal Lagrange strain` | solid | None |  |
| `DC max normal stress` | solid | None |  |
| `DC max shear stress` | solid | None |  |
| `DC octahedral natural strain` | solid | None |  |
| `DC octahedral shear strain` | solid | None |  |
| `DC specific strain energy` | solid | None |  |
| `DC strain energy density` | solid | None |  |
| `DC von Mises stress` | solid | None |  |
| `Huiskes-supply` | solid | `B` (default 0); `k` (E/M, default 0); `D` (L, default 0, ≥ 0) |  |
| `PFC math` | solid | `nf` (default 1); `e0` (default 0, > 0); `emax` (default 1, > 0); `plastic_response` |  |
| `PFC paper` | solid | `Y0` (≥ 0); `Ymax` (≥ 0); `w0` (0 ≤ x ≤ 1); `we` (0 ≤ x ≤ 1); `nf` (default 1); `r` (0 &lt; x ≤ 1) |  |
| `PFC user` | solid | None | `plastic_response` |
| `active_contraction` | solid | `ascl` (default 0); `Tmax` (default 1); `ca0` (default 1); `camax` (default 0); `beta` (default not set); `l0` (default not set); `refl` (default not set) |  |
| `area growth` | solid | `multiplier` | `fiber` (optional) |
| `circular` | solid | None |  |
| `ellipsoidal` | solid | `spa` (≥ 0) |  |
| `elliptical` | solid | `spa1` (≥ 0); `spa2` (≥ 0) |  |
| `fiber growth` | solid | `multiplier` | `fiber` (optional) |
| `fiber-CDF` | solid | `E` (P, ≥ 0) | `cdf` |
| `fiber-CDF-uncoupled` | solid | `E` (P, ≥ 0) | `cdf` |
| `fiber-NH` | solid | `mu` (P, default 0, ≥ 0) |  |
| `fiber-NH-uncoupled` | solid | `mu` (P, default 0, ≥ 0) |  |
| `fiber-entropy-chain` | solid | `N` (default 2, ≥ 0); `ksi` (P, ≥ 0); `mu` (P, ≥ 0); `n_term` (default 30) |  |
| `fiber-exp-linear` | solid | `c3` (P, ≥ 0); `c4` (≥ 0); `c5` (P, ≥ 0); `lambda` (≥ 1) |  |
| `fiber-exp-pow` | solid | `alpha` (≥ 0); `beta` (≥ 2); `ksi` (P, ≥ 0); `mu` (P, ≥ 0); `lam0` (≥ 1) |  |
| `fiber-exp-pow-linear` | solid | `E` (≥ 0); `alpha` (≥ 0); `beta` (≥ 2); `lam0` (> 1) |  |
| `fiber-exp-pow-uncoupled` | solid | `alpha` (default 0, ≥ 0); `beta` (default 2, ≥ 2); `ksi` (P, ≥ 0); `mu` (P, default 0, ≥ 0) |  |
| `fiber-natural-NH` | solid | `ksi` (≥ 0); `lam0` (≥ 1) |  |
| `fiber-pow` | solid | `ksi` (P, > 0); `beta` (≥ 2); `tension_only` (default true) |  |
| `fiber-pow-linear` | solid | `E` (P, > 0); `lam0` (> 1); `beta` (≥ 2); `tension_only` (default true) |  |
| `fiber-pow-linear-uncoupled` | solid | `E` (P, > 0); `lam0` (> 1); `beta` (≥ 2) |  |
| `fibers-2d-trapezoidal` | solid | `nth` (default 12) |  |
| `fibers-3d-fei` | solid | `resolution` (default -1) |  |
| `fibers-3d-gauss` | solid | `nph` (default 5); `nth` (default 10) |  |
| `fibers-3d-geodesic` | solid | `resolution` (default 0) |  |
| `fibers-3d-gkt` | solid | `nph` (default 7); `nth` (default 31) |  |
| `force-velocity-Estrada` | solid | `ascl` (default 0); `Tmax` (default 1); `ca0` (default 1); `camax` (default 0); `beta` (default 0); `l0` (default 0); `refl` (default 0); `alpha1` (default 0); `alpha2` (default 0); `alpha3` (default 0); `A1` (default 0); `A2` (default 0); `A3` (default 0); `a_t` (default 0); `force_velocity` (default true) |  |
| `general growth` | solid | `iso`; `ani` | `fiber` (optional) |
| `generation` | solid | `start_time` (default 0) | `solid` |
| `in-situ stretch` | solid | `stretch`; `isochoric` (default true) |  |
| `prestrain gradient` | solid | `ramp` (default 1); `F0` |  |
| `recruitment Weibull` | solid | `alpha` (≥ 0); `mu` (≥ 0); `ploc`; `max` (≥ 0) |  |
| `recruitment exponential` | solid | `alpha` (≥ 0); `mu0` (≥ 0); `mu1`; `scale` (> 0) |  |
| `recruitment gamma` | solid | `alpha` (> 0); `mu` (≥ 0); `max` (≥ 0) |  |
| `recruitment log-normal` | solid | `mu` (> 0); `sigma` (> 0); `max` (≥ 0) |  |
| `recruitment polynomial` | solid | `mu0` (≥ 0); `mu1`; `mu2` |  |
| `recruitment power` | solid | `alpha`; `mu0`; `mu1`; `scale` (> 0) |  |
| `recruitment quintic` | solid | `mumin` (≥ 0); `mumax`; `max` (≥ 0) |  |
| `recruitment user` | solid | None | `function` |
| `relaxation-CSexp` | solid | `tau` (t, > 0) |  |
| `relaxation-CSexp-dist-user` | solid | None | `tau` |
| `relaxation-Carreau` | solid | `tau0` (t, > 0); `lambda` (≥ 0); `n` (> 0) |  |
| `relaxation-Fung` | solid | `tau1` (t, > 0); `tau2` (t, > 0) |  |
| `relaxation-Malkin` | solid | `tau1` (t, > 0); `tau2` (t, > 0); `beta` (≥ 1) |  |
| `relaxation-Malkin-dist-user` | solid | None | `tau1`, `tau2`, `beta` |
| `relaxation-Malkin-distortion` | solid | `t1c0` (t, > 0); `t1c1` (t); `t1s0` (> 0); `t2c0` (t, > 0); `t2c1` (t); `t2s0` (> 0); `beta` (> 0) |  |
| `relaxation-Park` | solid | `tau` (t, > 0); `beta` (> 0) |  |
| `relaxation-Park-dist-user` | solid | None | `tau`, `beta` |
| `relaxation-Park-distortion` | solid | `tau0` (t, > 0); `tau1` (t, ≥ 0); `beta0` (> 0); `beta1` (≥ 0); `alpha` (≥ 0) |  |
| `relaxation-Prony` | solid | `t1` (t, default 1, ≥ 0); `t2` (t, default 1, ≥ 0); `t3` (t, default 1, ≥ 0); `t4` (t, default 1, ≥ 0); `t5` (t, default 1, ≥ 0); `t6` (t, default 1, ≥ 0); `g1` (default 0, 0 ≤ x ≤ 1); `g2` (default 0, 0 ≤ x ≤ 1); `g3` (default 0, 0 ≤ x ≤ 1); `g4` (default 0, 0 ≤ x ≤ 1); `g5` (default 0, 0 ≤ x ≤ 1); `g6` (default 0, 0 ≤ x ≤ 1) |  |
| `relaxation-exp-dist-user` | solid | None | `tau` |
| `relaxation-exp-distortion` | solid | `tau0` (t, > 0); `tau1` (t, ≥ 0); `alpha` (≥ 0) |  |
| `relaxation-exponential` | solid | `tau` (t, > 0) |  |
| `relaxation-power` | solid | `tau` (t, > 0); `beta` (> 0) |  |
| `relaxation-power-dist-user` | solid | None | `tau`, `beta` |
| `relaxation-power-distortion` | solid | `tau0` (t, > 0); `tau1` (t, ≥ 0); `beta0` (> 0); `beta1` (≥ 0); `alpha` (≥ 0) |  |
| `spherical` | solid | None |  |
| `structure-tensor` | solid | `spd` |  |
| `uncoupled active_contraction` | solid | `ascl` (default 0); `Tmax` (default 1); `ca0` (default 1); `camax` (default 0); `beta` (default 1); `l0` (default 1); `refl` (default 1) |  |
| `uncoupled fiber-entropy-chain` | solid | `N` (default 2, ≥ 0); `ksi` (≥ 0); `n_term` (default 30) |  |
| `uncoupled fiber-exp-linear` | solid | `c3` (≥ 0); `c4` (≥ 0); `c5` (≥ 0); `lambda` (≥ 1) |  |
| `volume growth` | solid | `multiplier` | `fiber` (optional) |
| `von-Mises-2d` | solid | `b` (≥ 0) |  |
| `von-Mises-3d` | solid | `b` (≥ 0) |  |
| `von-Mises-3d-two-axisym` | solid | `b` (≥ 0); `cosg` (0 ≤ x ≤ 1) |  |
| `diff-Albro-iso` | solute | `free_diff` (L^2/t, ≥ 0); `cdinv` (L^3/n, ≥ 0); `alphad` (≥ 0) |  |
| `diff-const-iso` | solute | `free_diff` (L^2/t, ≥ 0); `diff` (L^2/t, ≥ 0) |  |
| `diff-const-ortho` | solute | `free_diff` (L^2/t, > 0); `diff` (L^2/t, ≥ 0) |  |
| `diff-ref-iso` | solute | `free_diff` (L^2/t, ≥ 0); `diff0` (L^2/t, ≥ 0); `diff1` (L^2/t, ≥ 0); `diff2` (L^2/t, ≥ 0); `M` (≥ 0); `alpha` (≥ 0) |  |
| `osm-coef-Manning` | solute | `ksi` (default 1, ≥ 0); `co_ion` (default -1) | `osmc` |
| `osm-coef-const` | solute | `osmcoef` (default 1, ≥ 0) |  |
| `solub-Manning` | solute | `ksi` (default 1, ≥ 0); `co_ion` (default -1) | `solub` |
| `solub-const` | solute | `solub` (default 1, ≥ 0) |  |
| `solute` | solute | `sol` (default -1) | `diffusivity`, `solubility`, `supply` (optional) |
| `supply-Michaelis-Menten` | solute | `Vmax` (default 0, ≥ 0); `Km` (default 0, > 0) |  |
| `supply-binding` | solute | `kf` (default 0, > 0); `kr` (default 0, ≥ 0); `Rtot` (default 0, ≥ 0) |  |
| `supply-const` | solute | `supp` (default 0) |  |
| `supply-synthesis-binding` | solute | `supp` (default 0); `kf` (default 0, > 0); `kr` (default 0, ≥ 0); `Rtot` (default 0, ≥ 0) |  |
| `Newtonian fluid` | thermo-fluid | `kappa` (P.t, default 0, ≥ 0); `mu` (P.t, default 0, ≥ 0) | `khat` (optional), `muhat` (optional) |
| `Newtonian real vapor` | thermo-fluid | `mu` (P.t, default 0, ≥ 0) | `esat` (optional), `musat` (optional), `C0` (optional), `C1` (optional), `C2` (optional), `C3` (optional) |
| `constant thermal conductivity` | thermo-fluid | `K` (W/L.T, ≥ 0) |  |
| `ideal gas` | thermo-fluid | `M` (M/n, default not set, > 0); `ar` (default 0); `sr` (default 0) | `ao`, `cp` |
| `real gas` | thermo-fluid | `nva` (default 0); `nvc` (default 1) | `a0`, `A1` (optional), `A2` (optional), `A3` (optional), `A4` (optional), `A5` (optional), `A6` (optional), `A7` (optional), `C0`, `C1` (optional), `C2` (optional), `C3` (optional) |
| `real liquid` | thermo-fluid | `nvc` (default 0) | `psat`, `asat`, `ssat`, `esat`, `B1`, `B2` (optional), `B3` (optional), `cvsat`, `C1`, `C2` (optional), `C3` (optional) |
| `real vapor` | thermo-fluid | `Tc` (default 1, > 1) | `esat`, `psat`, `asat`, `ssat`, `cvsat`, `D0`, `D1` (optional), `D2` (optional), `D3` (optional), `D4` (optional), `D5` (optional), `D6` (optional), `C0`, `C1` (optional), `C2` (optional), `C3` (optional) |
| `real vapor thermal conductivity` | thermo-fluid | `Kr` (W/L.T, default 0) | `esat` (optional), `Ksat` (optional), `C0` (optional), `C1` (optional), `C2` (optional), `C3` (optional) |
| `temp-dependent thermal conductivity` | thermo-fluid | `Kr` (W/L.T, default 0) | `Khat` |

## Springs and similar

7 features.

| Name in file | Module | Settings | Holds |
|---|---|---|---|
| `Hill` | solid | `Vmax` (default 1); `ac` (default 0); `Fmax` (default 1); `Ksh` (default 1); `Lmax` (default 1); `L0` (default 0) | `Sv` (optional), `Ftl` (optional), `Fvl` (optional) |
| `discrete composite` | solid | None | `mat` |
| `experimental spring` | solid | `E` (default 0); `sM` (default 0); `sm` (default 0) |  |
| `linear spring` | solid | `E` (default 1, > 0) |  |
| `nonlinear spring` | solid | `scale` (default 1); `measure` (default 0) | `force` |
| `tension-only linear spring` | solid | `E` (default 0, > 0) |  |
| `torsion spring` | solid | `r` (default 0) |  |

