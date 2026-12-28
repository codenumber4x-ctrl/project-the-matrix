# Hearing: from sound to nerve signals

**Goal:** follow one sound from the air in front of the head to the signals of the hearing nerve, on true human anatomy,
with published models, and compare every link with measured human ears.

Hearing is a full test case, as [decision 0026](../decisions/0026-inner-ear-as-a-test-case.md) says. It uses nearly every
part of the platform at once: sound, vibration, flexible solids, fluid, electricity, and nerves.

```mermaid
flowchart TD
  A["Sound in front<br/>of the head"] --> B["1 Outer ear<br/>and ear canal"]
  B -->|"pressure at eardrum"| C["2 Eardrum and<br/>three small bones"]
  C -->|"flow at stirrup"| D["3 Fluid and<br/>basilar membrane"]
  D -.->|"pressure pushes back"| C
  D -->|"shear of hair bundle"| E["4 Inner hair cell"]
  E -->|"voltage"| F["5 Synapse and<br/>hearing nerve"]
  F -->|"spikes"| G["6 Path to the brain"]
  classDef first fill:#ffe8a3,stroke:#946c00,color:#000
  classDef later fill:#e5e7eb,stroke:#6b7280,color:#000
  class B,C,D,E,F first
  class A,G later
```

Yellow is the first chain. Grey is only planned. Links 2 and 3 push on each other, so they are solved together. All other
links pass their result forward only.

## What the first chain covers, and what is only planned

| Link | First chain | Only planned |
|---|---|---|
| 1 Outer ear and canal | One measured table, for sound from the front | Directions, a real head and canal, sound in 3D |
| 2 Middle ear | A circuit of masses, springs, and dampers, fitted to human ears | Eardrum, bones, and ligaments in 3D, ear muscles, air behind the eardrum |
| 3 Cochlea | One line of 701 or 3,501 slices with active hair cells | Fluid and membranes in 3D, first passive, then active |
| 4 Inner hair cell | One electric circuit for each place | A cross-section of the organ of Corti |
| 5 Synapse and nerve | Three pools of vesicles, rate and spikes | Nerve fibres with their own membrane equations |
| 6 Path to the brain | Nothing | Cochlear nucleus and inferior colliculus, then two ears together |
| Balance organs | Nothing | The three canals, then the organs that sense gravity |

The first chain needs **no shape at all**. It runs without the private ear files. The shapes in
[ear shapes](../references/ear-shapes.md) serve the 3D links.

## How far to trust a number on this page

| Mark | Meaning |
|---|---|
| None | Read in the source itself, by us |
| (r) | Read by a page reader. Check it once by eye before it is cited outside |
| (a) | Only the abstract was read |
| (u) | Unverified. Taken from a search result, or no source found |
| Own run | Result of our small trial program of 28 December 2026. Not a measurement |

SI units are used. A swinging value has the time factor `exp(i w t)`, with `w = 2 pi f` and `s = i w`. A sound level `L` in
dB has a peak pressure of `20e-6 sqrt(2) 10^(L/20)` Pa. Positive pressure pushes the eardrum in. Positive movement of the
stirrup goes into the cochlea. Positive movement of the membrane goes toward the scala tympani, the lower duct.

## From simple to exact 3D

| Level | Outer ear | Middle ear | Cochlea | Hair cell and nerve | Use |
|---|---|---|---|---|---|
| 1 | Measured table | Circuit | Frequency by frequency, fixed gain | Resting values | Quick check, under a second |
| 2, **first chain** | Measured table | Circuit in time | Line in time, gain falls with level | Circuit and pools, rate or spikes | Everyday answers, seconds |
| 3 | Canal as a tube with changing width | Circuit, or 3D | Line | As level 2 | Differences between people |
| 4 | Air in 3D | Shells and solids in 3D | Fluid and membranes in 3D, passive | As level 2 | True anatomy |
| 5 | As level 4 | As level 4 | 3D with forces of the outer hair cells | Slice of the organ of Corti | Research |

Any link can be at any level, because each join passes the same values:

| Join | Values | Rule |
|---|---|---|
| 1 to 2 | Pressure at the eardrum | One way at levels 1 and 2. With a canal, the eardrum's resistance goes back too |
| 2 to 3 | Volume flow into the cochlea, pressure back | Flow is kept. Never set the fluid's speed equal to the stirrup's speed |
| 3 to 4 | Shear between root and tip of the hair bundle, in metres | One place, one cell |
| 4 to 5 | Voltage inside the cell | Rest is -57.66 mV in both |
| 5 to 6 | Spikes for each second and fibre | 13 fibres with high, 3 with medium, and 3 with low resting rate at each place |

## Link 1: outer ear and ear canal

**First chain.** Level at the eardrum is the level in the free field plus a measured gain `H`, for sound from the front.

```text
L_eardrum = L_free + H(f)          H is read on a straight line in log(f)
```

| Hz | 100 to 200 | 250 | 500 | 1000 | 1600 | 2000 | 2500 | 3150 | 4000 | 6300 | 8000 | 10000 | 16000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| H in dB | 0 | 0.5 | 2.0 | 3.5 | 5.0 | 12.5 | 18.5 | 15.5 | 13.0 | 5.0 | 2.0 | 7.0 | 5.5 |

These are the values of a standard head, [ITU-T P.58](https://www.itu.int/rec/T-REC-P.58-202303-I), table 2, which also
gives the values between them and a tolerance for each.
**Open conflict:** [Hammershøi and Møller 1996](https://vbn.aau.dk/ws/files/227875888/1996_Hammersh_i_and_M_ller_JASA.pdf)
describe about 10 dB at 1.5 kHz in 12 people (r). The table gives about 4.6 dB there.

**Later, canal as a tube with losses.** Pieces of length `L` with their own area `S` and radius `r` are multiplied:

```text
Zv = (i w rho/S) / (1 - Fv)            Yt = (i w S/(rho c^2)) (1 + (gamma - 1) Ft)
Fv = 2 J1(kv r) / (kv r J0(kv r))      kv = sqrt(-i w rho/mu)       Ft the same with kt = sqrt(-i w rho Cp/kappa)
G = sqrt(Zv Yt)     Zch = sqrt(Zv/Yt)
[p; U]in = [cosh(G L), Zch sinh(G L); sinh(G L)/Zch, cosh(G L)] [p; U]out          p_out = Z_eardrum U_out
```

A plain tube closed by the circuit of link 2 gives a peak of 26 to 27 dB (own run). The measured one is about 14 dB (r). So
the canal is **not** joined in the first chain.

**Later, air in 3D.** `div(grad p) + (w/c)^2 p = 0` in the air, `grad p . n = rho w^2 u . n` on a moving wall, and an open
outer edge that lets sound leave. The head and canal must come from one person.

## Link 2: middle ear

**First chain.** A circuit of [O'Connor and Puria 2008](https://doi.org/10.1121/1.2817358) (a), fitted to the mean of human
temporal bones.

```text
Zs  = Afp^2 (Ms s + Ral + Zc + (Kal + Krw)/s)      stirrup, its ring, cochlea, round window
Zj  = Rj + Kj/s                                    joint of anvil and stirrup
Zb  = Mi s + 1/(1/Zs + 1/Zj)                       with the anvil
Zm  = Rmi + Kmi/s                                  joint of hammer and anvil
Z2  = 1/(1/Zb + 1/Zm)
Zoc = (Mm s + Rm + Km/s + Z2/N^2) / Atm^2          seen from the eardrum
U   = p_eardrum / (Zoc cosh(s T) + Z0 sinh(s T))   the eardrum is a line with a delay T
v_hammer = U/Atm      v_anvil = (v_hammer/N) Zm/(Zm + Zb)      v_stirrup = v_anvil Zj/(Zj + Zs)
```

`Zc` comes from link 3. It replaces the resistor `Rc = 1.99e10` Pa s/m³ of the paper. Never use both.

| Symbol | Meaning | Value |
|---|---|---|
| Atm, Afp | Eardrum and footplate area | 6.0e-5 and 3.14e-6 m² |
| N | Lever ratio | 1.3 |
| Mm, Rm, Km | Hammer | 3.24e-6 kg, 0.140 N s/m, 504 N/m |
| Mi | Anvil | 7.30e-6 kg |
| Rmi, Kmi | Joint of hammer and anvil | 4.56e-2 N s/m, 1.46e3 N/m |
| Rj, Kj | Joint of anvil and stirrup | 3.04e-2 N s/m, 1.00e4 N/m |
| Ms | Stirrup | 3.55e5 kg/m⁴ |
| Ral, Kal | Ring ligament of the stirrup | 1.0e10 Pa s/m³, 0.81e14 Pa/m³ |
| Krw | Round window | 0.30e14 Pa/m³ |
| Z0 | Line of the eardrum | 1.05e8 Pa s/m³ |
| T | Delay of the eardrum | 40 µs, **fitted by us, not published** |

Sources: [Heslinga 2013](https://fse.studenttheses.ub.rug.nl/11566/1/Oscar_Heslinga_2013_TWM.pdf), appendix C, checked against
[Guan 2025](https://pmc.ncbi.nlm.nih.gov/articles/PMC12304123/), table 1. `Z0` is in Guan only.

In time, with `x` and `v` as movement and speed of hammer `u`, anvil `i`, and stirrup `s`:

```text
fL(t) = p_eardrum(t) - bR(t - T)     fR(t) = fL(t - T)     bR = fR - Z0 Atm v_u     PR = 2 fR - Z0 Atm v_u
Fm = Kmi (x_u/N - x_i) + Rmi (v_u/N - v_i)        Fj = Kj (x_i - x_s) + Rj (v_i - v_s)
Mm v_u' = Atm PR - Rm v_u - Km x_u - Fm/N         Mi v_i' = Fm - Fj
Afp^2 Ms v_s' = Fr - Afp p(0)                     Fr = Fj - Afp^2 (Ral v_s + (Kal + Krw) x_s)
```

**Later, 3D.** `(-w^2 M + i w C + K) u = F`, with the eardrum as a shell, the bones as solids, ligaments as solids or
springs, and the air behind the eardrum. The best open start is
[Ebrahimian 2023](https://pmc.ncbi.nlm.nih.gov/articles/PMC10163043/) (r):

| Part | Stiffness E | Density | Poisson | Damping a, b in `C = a M + b K` |
|---|---|---|---|---|
| Eardrum, 74 µm | 12 MPa | 1200 kg/m³ | 0.49 | 700 /s, 4e-6 s |
| Hammer, anvil, stirrup | 14 GPa | 2390, 2150, 2200 kg/m³ | 0.3 | 0, 4e-7 s |
| Both joints | 30 MPa | 1100 kg/m³ | 0.49 | 0, 1.3e-4 s |
| Ring ligament of the stirrup | 1.4 MPa | 1200 kg/m³ | 0.49 | 0, 1.3e-4 s |
| Other ligaments | 2 to 4.9 MPa | 1200 kg/m³ | 0.49 | 0, 1.3e-4 s |

Stiffness differs widely between papers: 12 to 35 MPa for the eardrum in the models, and up to 320 MPa for its patterns above
8 kHz (r). It is a range to test, not a fact. Never mix values of two sets.

**Ear muscles** fit the focus on human-like muscles. Static pulls in human temporal bones lower the stirrup's speed below about
1 kHz by about 10 dB for the tensor tympani, and 5 dB for the stapedius ([Cho 2023](https://doi.org/10.1016/j.heares.2023.108721),
a). The pull forces were not found. Until then this is a target, not a model.

## Link 3: fluid and basilar membrane

**First chain.** The active human line model of [Neely and Rasetshwane 2017](https://pmc.ncbi.nlm.nih.gov/articles/PMC6578578/). In
every slice, mass 1 is the membrane with the organ of Corti, and mass 2 is the tectorial membrane.

```text
fluid        d2p/dx2 = (2 rho/H) b x1''                     p = upper minus lower duct
mass 1       m1 x1'' = p - c1 x1' - k1 x1 - c3 xc' - k3 xc + g k4 xc
mass 2       m2 x2'' = c3 xc' + k3 xc - c2 x2' - k2 x2      xc = x1 - x2, the shear of the hair bundle
gain         g = 1 for |xc| <= dm          g = 1/(1 + a ln(|xc|/dm)) above
base, apex   dp/dx = -2 rho (Afp/A0) v_s'          p(L) = 0
```

For one frequency at a fixed gain, with `Z1 = m1 s + c1 + k1/s`, the same for `Z2`, and `Z3 = c3 + k3/s`:

```text
Hc = Z2/(Z2 + Z3)      Zp = (Z1 + (Z3 - g k4/s) Hc)/b      p'' = (2 rho s/(H Zp)) p      Zc = p(0)/(v_fluid A0)
```

`X = xc (1 + (0.234 xc)^6)`, where `xc` is here the distance from the base in cm.

| | Value | | Value |
|---|---|---|---|
| k1 | 2.394e9 exp(-2.666 X) N/m³ | k3 | 3.151e9 exp(-2.909 X) N/m³ |
| c1 | 8714 exp(-1.394 X) N s/m³ | c3 | 10.49 exp(-0.103 X) N s/m³ |
| m1 | 0.07417 exp(-0.063 X) kg/m² | k4 | 4.045e9 exp(-2.795 X) N/m³ |
| k2 | 3.036e9 exp(-3.476 X) N/m³ | H | 1.0e-3 exp(-0.4 xc) m |
| c2 | 19790 exp(-1.247 X) N s/m³ | b, a | 0.05, 0.05 |
| m2 | 0.3417 exp(-0.083 X) kg/m² | dm | 6e-11 m |
| L, rho | 0.035 m, 1000 kg/m³ | A0 | 6.3e-6 m² |

All (r), changed from cgs units. Three points to know:

- The paper prints `k4` without `X`. With `X`, every peak falls on the known map, so we take this as a misprint.
- `A0` is from [Liu and Neely 2010](https://pmc.ncbi.nlm.nih.gov/articles/PMC2865700/). It joins two models, and is not anatomy. A real
  duct near the base has about 2.3 mm² ([Avci 2014](https://pmc.ncbi.nlm.nih.gov/articles/PMC4265794/), r).
- The end at the apex, the absolute value in the gain, and the sign of excitation are our reading. The paper does not state them.

**Later, 3D and passive.** This is the main target, because in people the bony shelf and the soft bridge beside the membrane move
too. The membrane alone makes 27 % of the moved area below its best frequency
([Raufer 2019](https://pmc.ncbi.nlm.nih.gov/articles/PMC6628837/), r).

```text
fluid      i w rho u = -grad p + div(mu (grad u + grad u^T))        i w p/(rho c^2) + div u = 0
solid      -w^2 rho_s U = div sigma          sigma = (1 + i eta) C : strain
at a wall  u = i w U, and equal traction on both sides
no viscosity: div(grad p) + (w/c)^2 p = 0, with grad p . n = rho w^2 U . n
```

| Part | [Tubelli 2025](https://pmc.ncbi.nlm.nih.gov/articles/PMC12411332/) (r), box shape | [Kersten 2024](https://doi.org/10.5281/zenodo.13897017), true shape |
|---|---|---|
| Membrane and bridge, E across | 100 MPa, tuned | 3500 MPa at the base to 1750 MPa at the apex |
| E along | 0.1 MPa | A hundredth of that |
| Thickness | 4 µm to 0.45 µm | Membrane 7.1 µm to 0.82 µm. Bridge from 20 µm down to that |
| Bony shelf | Plates 10 GPa, middle 3 GPa, tuned | Plates 8 GPa, inside 30 kPa |
| Fluid | Water with viscosity | 1500 m/s, 1000 kg/m³, no viscosity |
| Round window | 1.4 MPa, 70 µm | 0.2 MPa, 70 µm |

Thickness and stiffness belong together. Take both from one model. No direct measurement of the stiffness of the human
membrane was found.

**Later, active in 3D.** The outer hair cells pull and push along their real tilt. Their gain depends on the movement
itself. Such a study must run in time, or repeat each frequency until movement and gain agree.

## Link 4: inner hair cell

**First chain.** The circuit of [Verhulst, Altoè, and Vasilkov 2018](https://doi.org/10.1016/j.heares.2017.12.018), for each place.

```text
u = -Gu xc'                                                   movement of the bundle
m_inf = 1/(1 + exp((x0 - u)/s0) (1 + exp((x0 - u)/s1)))       tau_m m' = m_inf - m
k_inf = 1/(1 + exp(-(V - V05)/sk))                            tau_f nf' = k_inf - nf      tau_s ns' = k_inf - ns
Cm V' = -(Gmax m (V - EP) + GK nf (V - Ef) + GK ns (V - Es))
```

| Symbol | Value | From |
|---|---|---|
| Cm, Gmax, GK (each) | 12.5 pF, 30 nS, 230 nS | Gerbil |
| V05, sk | -31 mV, 10.5 mV | Gerbil |
| EP | 90 mV | Set by the authors |
| x0, s1, s0 | 20, 16, 48 nm | s1 gerbil, the rest set by the authors. Their table swaps s0 and s1, their text and code do not |
| Ef, Es, tau_f, tau_s | -71 mV, -78 mV, 0.3 ms, 8 ms | Guinea pig |
| tau_m | 50 µs | Animal not checked |
| **Gu** | **4.94e-3 s** | **Fitted by us, once, at the hearing threshold at 1 kHz** |

No measured currents of human cochlear hair cells were found, so every electric value is from animals. Above about 45 dB at the eardrum, the
bundle would move further than is realistic: 3.3 µm at 80 dB (own run). Use only the voltage there.

**Later.** A slice of the organ of Corti with fluid under the tectorial membrane would replace `Gu` by physics.

## Link 5: synapse and hearing nerve

**First chain.** Three pools of vesicles, from the same paper, with one correction.

```text
Vhalf = s ln((kmax - kSR)/kSR) + V_rest
n_inf = sqrt(1/(1 + exp(-(V - Vhalf)/s)))                      tau_Ca n' = n_inf - n
y = kmax n^2 q/M_rest      r = aq max(l/Lp - q/M, 0)           release and refill
q' = r - y                 l' = al (1 - l/Lp) - r              ready and reserve pool
P = (A - R) y dt           A = share that did not fire in the last ta
R[n+1] = exp(-dt/ta) R[n] + share that fired ta ago
```

| Symbol | Value | Symbol | Value |
|---|---|---|---|
| kmax, low, medium, high | 800, 1000, 3000 /s | al, aq | 300, 700 /s |
| kSR, low, medium, high | 1, 10, 70 /s | Lp, M | 60, 14 vesicles |
| s, tau_Ca | 1.5 mV, 0.2 ms | ta | 0.6 ms |

- **Correction:** the published program has a factor in the last line that nearly removes the effect. The paper's own equation 15
  does not. Without the factor, the rate agrees with random single spikes: 244.6 against 245.0 for each second (own run).
- **Spikes:** a release happens at random with rate `y`. It makes a spike if the fibre is ready. After a spike it is not ready for
  0.6 ms plus a random time with a mean of 0.6 ms.
- **Licences:** the program of these authors must not be passed on. We write ours from the equations. The same holds for the
  [model of Bruce 2018](https://doi.org/10.1016/j.heares.2017.12.016), whose files state no licence.

## Link 6: path to the brain (planned)

| Station | In Z-Anatomy | Model |
|---|---|---|
| Hearing nerve | Yes, but it ends 11.9 mm before the next station | Delay from length and speed |
| Cochlear nucleus, front and back | Yes | Excitation, then delayed inhibition |
| Superior olive, lateral lemniscus | **No** | None chosen. Here both ears meet, which gives direction |
| Inferior colliculus | Yes | As the cochlear nucleus |
| Medial geniculate body, transverse temporal gyri | Yes | None chosen. Shown only |

Verhulst 2018, equation 17 and table 1, gives both modelled stations, where `*` means convolution:

```text
r_out(t) = A [ (t/te^2) exp(-t/te) * r_in(t)  -  S (t/ti^2) exp(-t/ti) * r_in(t - D) ]
```

| | A | S | D | te | ti |
|---|---|---|---|---|---|
| Cochlear nucleus | 1.5 | 0.6 | 1 ms | 0.5 ms | 2 ms |
| Inferior colliculus | 1 | 1.5 | 2 ms | 0.5 ms | 2 ms |

**Human measurement:** electrodes on the head show waves after a click. Wave I comes from the nerve. The authors take wave III from
the cochlear nucleus and wave V from the inferior colliculus. In 60 adults with normal hearing at 85 dB nHL
([Cargnelutti 2017](https://pmc.ncbi.nlm.nih.gov/articles/PMC9444743/), tables 1 and 2):

| | Wave I | Wave III | Wave V | I to III | III to V | I to V |
|---|---|---|---|---|---|---|
| Mean, SD in ms | 1.29, 0.09 | 3.42, 0.15 | 5.27, 0.18 | 2.13, 0.14 | 1.85, 0.18 | 3.98, 0.21 |

A second group of 30 people gave 1.65 and 5.59 ms for waves I and V at 80 dB nHL
([Stamper and Johnson 2015](https://pmc.ncbi.nlm.nih.gov/articles/PMC4374361/), table 2), so I to V is 3.94 ms. We test the times
between waves, because the start depends on the earphone. No source was found that turns this click level into pascals for our
chain.

## Balance organs (planned, a later step)

The three canals share the fluid and the nerve with the cochlea. Turning the head leaves the fluid behind, which bends the
cupula, a soft flap. The published simple model has two times:

```text
(1 + tc s)(1 + tf s) V = B tc s W          V = volume moved at the cupula, W = turning speed
tc = 8 mu beta R / (pi b^4 K)              tf = rho b^2 / (2.4^2 mu)
```

Human values from [Squires 2004](https://arxiv.org/abs/physics/0305100), table I: large radius `R` 3.2 mm, duct radius `b` 0.16 mm, duct angle
`beta` 250 degrees, viscosity `mu` 0.001 Pa s, density 1000 kg/m³, and `K` 13 GPa/m³. This gives `tc` = 4.2 s and `tf` = 4.4 ms. `K` was
calculated from the measured 4.2 s, so that time is no test. A turn of 2 degrees for each second, which people just notice, moves
35 pL. The line with both times is our writing of the paper's two formulas, and `B` is that volume divided by the speed.

Shapes: Z-Anatomy has the outer wall of the canals. IE-Map, below, has the inner canals with cupulae, utricle, and saccule. Values for the organs
that sense gravity have not been looked up.

## Which tool solves which link

Checked in our [feature lists](../inventories/febio-solving.md) and in each tool's own files on 28 December 2026.

| Tool | Can | Cannot, or not found | Use here |
|---|---|---|---|
| **FEBio 4.13** | Fluid and solid together in time steps, with [fluid on both sides of a shell](https://github.com/febiosoftware/FEBio/blob/32ae206ff/FEBioFluid/FEFluidFSITraction.cpp). Shells, springs, stiffness that differs by direction, large pulls of the ear muscles | Solving one frequency at a time. Its [analysis](https://github.com/febiosoftware/FEBio/blob/32ae206ff/FEBioFluid/FEFluidFSIAnalysis.cpp) knows only "steady-state" and "dynamic", and our list of 23 analyses and 14 solvers has no harmonic or modal one. Air as sound waves in open space | Static pull and pressure. Short runs in time, as a second answer |
| **FEniCSx** | Own equations with [complex numbers](https://github.com/FEniCS/dolfinx/blob/main/python/demo/demo_helmholtz.py), so one frequency at a time, with viscosity. Different unknowns on parts of one mesh | Ready-made shells, ligaments, or ear models. We write each equation | **First choice for 3D sound, fluid, and solids** |
| MFEM | Complex systems for [vibration with damping](https://github.com/mfem/mfem/blob/master/examples/ex22.cpp), also on graphics cards | A ready example that joins sound and solids | The same equations, if they get too large for FEniCSx |
| MOOSE | Sound in fluid [joined to a solid](https://github.com/idaholab/moose/blob/next/modules/fsi/doc/content/modules/fsi/index.md), on many computers | Viscosity in that fluid (u). Frequency by frequency was not confirmed | Not needed at first |
| Kratos | [Harmonic analysis](https://github.com/KratosMultiphysics/Kratos/tree/master/applications/StructuralMechanicsApplication) of structures, with shells and springs | Sound in fluid was not found in the parts we use | Second answer for the middle ear without fluid |
| Project Chrono | Shells, solids, and joints in time | Fluid or sound inside the cochlea. Its page about vibration could not be opened | Ear bones as rigid bodies in motion of the head. Not for hearing |
| preCICE | Joins two solvers in time, with [repeats](https://precice.org/docs/configuration/basics/acceleration/) inside each step | It exchanges values in time, not complex values of one frequency by itself | Middle ear in one tool, fluid in another. Not for the membrane, see below |
| SUNDIALS | Links 2, 4, and 5 as ODEs with a chosen error | Remembering the past. The delay in the eardrum and the unready time of a nerve need our own memory | Second answer for the first chain, which has its own fixed steps |
| PFFDTD | Sound waves in rooms, with absorbing walls | Curved walls: they become [stairs](https://github.com/bsxfun/pffdtd). No viscosity, no moving wall | Room up to the head. Not the canal |
| Pyroomacoustics | Rays in rooms | Waves round a head | Room |
| TouchSim, NEURON | Touch nerves, networks | Hearing. TouchSim has no hearing fibres. NEURON could carry the fibres later | Later, link 6 |

**None of the planned tools has:** a ready model of an ear, outer hair cells, or a hair cell synapse. None joins a fluid with
viscosity to thin shells, one frequency at a time, without equations that we write.

**Candidates to compare with,** not chosen:

- [Code_Aster](https://docaster-en-codeaster-doc-4113bb35b8213385c636b94f1536856d7f617.gitlab.io/manuals/man_r/r5/r5.05.03/_quation_harmonique.html)
  solves sound in fluid and solids together, one frequency at a time. Ebrahimian used it for the middle ear. Its viscosity-free fluid
  is enough for a first cochlea.
- [Elmer](https://www.nic.funet.fi/pub/sci/physics/elmer/doc/ElmerModelsManual.pdf) solves the fluid with viscosity one frequency at a time
  (chapter 13), and its sound equation (chapter 12) takes the movement of a solid. Chapter 13 assumes an ideal gas, so it suits the
  ear canal, and must be checked before it is used for the watery fluid of the cochlea.

### Can FEBio do 1 kHz with fluid on both sides?

**Yes in principle, at a high price, and not tried yet.** Its fluid can stand on both sides of a shell, with one load for each
face. But it must follow every swing. Our count:

| | Steps in time | One frequency at a time |
|---|---|---|
| One tone of 1 kHz | 40 steps for each swing, about 10 ms to settle: 400 steps, each with several solves | 1 solve |
| All tones to 10 kHz | A click followed for 20 ms in steps of 2.5 µs: 8,000 steps | 18 solves in the study of Tubelli |
| Damping | Must be turned into a form for time | As measured for each frequency |

The water moved along with the membrane weighs far more than the membrane. For a wave of 1.25 mm it is about 0.2 kg/m² on each side,
against 0.0044 kg/m² for 4 µm of membrane (our estimate). So two programs that take turns would need many repeats or fail. Fluid
and membrane belong in one solve.

## Size and cost of a full 3D cochlea

| Item | Value |
|---|---|
| Published box model with viscosity (Tubelli 2025, r) | 469,919 elements, 3,962,263 unknowns. About 30 minutes for each frequency on 40 cores, in a computer with 512 GB. 18 frequencies, so about 9 hours |
| Published true shape (Kersten 2024, our count) | 98,177 points and 579,868 four-corner elements. With ten-point elements about 0.8 million points |
| Length of the wave | 1.25 mm at 12 kHz, 1.8 mm from the base (Tubelli, r). At least 6 elements for each wave ([Elliott 2018](https://pmc.ncbi.nlm.nih.gov/articles/PMC5854296/), r) |
| Width of the membrane | About 0.14 mm near the base and 0.57 mm near the apex ([Raufer 2020](https://pmc.ncbi.nlm.nih.gov/articles/PMC7270316/), r). It decides the element size, not the wave |
| Layer at a wall where viscosity acts, `sqrt(2 mu/(rho w))` | 56 µm at 100 Hz, 18 µm at 1 kHz, 5.6 µm at 10 kHz, for 0.001 Pa s |

| Our plan | Unknowns, estimated | Where |
|---|---|---|
| Slice of 1 mm, with viscosity | Below 0.3 million | Laptop |
| Whole cochlea without viscosity, membrane as a shell | About 1 million | Workstation. Laptop to be measured in trial T14 |
| Whole cochlea with viscosity | 4 to 10 million | One cluster computer with much memory. Each frequency is a job of its own, so they run side by side |
| Active cochlea in time | As above, times thousands of steps | Cluster, research only |

These are estimates, not measurements. T14 measures memory and time on a small case first. The membrane must be a shell: as a
solid with elements of 5 µm, one layer over its 14.5 mm² would need about 1.3 million triangles.

## Shapes we have, and shapes that are missing

The [ear shapes](../references/ear-shapes.md) page gives sizes, faults, and meshes. In short: hammer and anvil are true to size. The
eardrum and stirrup are too large. The cochlea is a tube for only 0.7 of a turn, so it **cannot** be used for link 3. The temporal bone is
solid.

| Missing in Z-Anatomy | Open scan that has it | Licence | Size |
|---|---|---|---|
| Ear canal, ducts of the cochlea, round window, a second set of bones | [OpenEar](https://doi.org/10.5281/zenodo.1473724), 8 human temporal bones. Closed surfaces in one frame | CC BY 4.0 | 59 GB in 8 files. The 12 small surfaces of one ear are 2.6 MB, and can be read alone |
| Ducts, bony shelf, bridge, basilar membrane, spiral ligament, windows, ready mesh | [Kersten 2024](https://doi.org/10.5281/zenodo.13897017) | CC BY 4.0 | 19.6 GB. The first 15 MB hold mesh and values |
| Whole outer ear with canal, on a head | [IHA heads](https://doi.org/10.5281/zenodo.16949997), 58 people | CC BY-NC-SA 4.0, not for sale | 716 MB |
| Ligaments, joints, and muscles of the ear bones | [University of Antwerp](https://www.uantwerpen.be/en/research-groups/bimef/downloads/middle----inner--ear/human--homo-sapiens-/), one ear | Free for non-commercial science, with citation (r). Owner must clear it | 23 MB, coarse version |
| Thickness of the eardrum, place by place | The same page, five ears | The same | 19 to 32 MB each |
| Inner canals, cupulae, utricle, saccule | [IE-Map](https://zenodo.org/records/10625570), average of 126 ears | CC BY 4.0 | 315 MB |
| Outer wall of the inner ear, 23 people | [Human bony labyrinth](https://doi.org/10.5281/zenodo.3355272) | CC BY 4.0 | 695 MB |
| Upper ligament of the hammer | None found as a shape | | |
| Reissner's and tectorial membrane, organ of Corti, hair cells, synapses | None found as a shape | | |
| Superior olive, lateral lemniscus | Not searched yet | | |

What has no shape is **not drawn**. It becomes an equation, a spring, or a point along the membrane, and the result says so. The
licences of the Zenodo records were read on 28 December 2026.

**Joining ears of different people.** Outer ear, middle ear, and cochlea come from different heads. Best keep each link within one
person and pass only pressure and flow. Where two shapes must touch, as the stirrup and its window do, one is moved, turned, and
scaled, and the remaining gap is stated. Whether that is allowed is a question for the owner below.

**Keep apart.** All ear shapes, and meshes and pictures made from them, stay in `.anatomy/ear` or a user's own folder. They are marked
private, and never enter this repository or an export by themselves.

## Settings a user sees

| Guided | Full |
|---|---|
| Sound: tone, click, speech, or recording, with its level | Direction, one ear or two |
| Detail: quick, normal, true anatomy | Level of each link by itself |
| Ear: average adult | Every value of every link, with its source, animal, and range |
| Result: threshold, map, voltage, or spikes | Places along the membrane, fibre kinds, random seed |
| Outer hair cells: healthy or lost | Gain at each place, strength of the ear muscles |
| | Slices, step in time, frequencies, mesh sizes, damping, tool for each 3D link |

## Results

- Level at the eardrum, movement of hammer and stirrup, and pressure in both ducts, against frequency
- Travelling wave along the membrane as a film, and the place of the strongest movement for each tone
- Shear of the bundle, voltage, rate, and spikes at chosen places
- A picture of rate by place and time, called a neurogram
- Hearing threshold beside the measured one, with the range of people
- A list with every result: measured on people, measured on animals, or fitted, and every known failure

## Failures and what the user is told

| Problem | Message or action |
|---|---|
| Level above the valid range | "The bundle moves further than is realistic above about 45 dB at the eardrum. Use the voltage and rate only" |
| Frequency outside 125 Hz to 8 kHz | Warning. No comparison with people was made there |
| A known failed comparison touches the chosen result | Shown beside the result, with the size of the error |
| Resistor and cochlea both chosen as load | Refused. The load would be counted twice |
| Time step too large, or no steady rest | The step that works, and the first link that went wrong |
| Shape has no usable duct, as in Z-Anatomy | Stops, with the number of turns found |
| Two ears joined with a gap | Largest gap and overlap, and its effect on the area |
| Mesh too coarse for wave or membrane | Frequency up to which it is good |
| Private shapes in an export | Left out and listed |

## First answers of the first chain

From our trial program, before any code in the platform. The reference values of links 2 and 3 were calculated twice, by two
separately written programs, with the same result.

| Compared with people | Result |
|---|---|
| Stirrup speed for each pascal, 366 ears | **Passes** at all 8 frequencies |
| Pressure across the membrane, near 1 kHz | **Passes**, 20.3 dB in a range of 10 to 28 dB |
| Resistance of the cochlea | Passes from 250 to 2000 Hz. **Fails** at 125 Hz, 12.4 dB too low |
| Place of each tone | Within 0.1 mm of the known map. The model was built to follow it |
| Sharpness of tuning at 1, 2, 4, 8 kHz | **Fails**: 10.7, 18.6, 35.7, 44.7. Too sharp above 1 kHz, too broad at 1 kHz |
| Delay at 40 dB, 1 to 8 kHz | **Fails**: 2.55 to 0.95 ms, about half of the estimate from sounds sent back by the ear. That estimate is disputed |
| Delay inside ears with implants | Passive: passes at 250, 500, and 1000 Hz, **fails** at 2 and 4 kHz |
| Passive movement against dead human ears | **Fails**: 12.9 dB, where 32 to 33 dB was measured |
| Resting rate of the nerve | **Fails**: 46 for each second, limit 5 to 39 |
| Fast tiring of the nerve | **Fails**: 4.2 ms, limit 2.3 to 3.1 ms |
| Hearing threshold | Passes at 250, 500, 2000, 6300, and 8000 Hz. **Fails** at 125, 3150, and 4000 Hz, by 9.3, 11.8, and 15.5 dB |

Only two numbers are fitted, `T` and `Gu`. No further number is changed to make a failed test pass. The failures are stored
as known failures, so a change that alters one is noticed.

## Steps in order

| Step | Work | Passes if | If it fails |
|---|---|---|---|
| H1 | Link 2 with the resistor `Rc` | Matches the reference table within 0.1 dB, and stays in the range of 366 ears | Check the circuit. Values are fixed |
| H2 | Link 3, one frequency at a time | Reference table within 1 %. Map within 1 mm | Check slices and ends |
| H3 | Join 2 and 3, then in time | Time and frequency agree within 0.3 dB | Smaller step, or the join counts something twice |
| H4 | Links 4 and 5 | Reference values. Rate within 1 % of 20,000 random fibres | Check step and rest |
| H5 | Fit `Gu` once. Threshold test, known failures stored | All tests run, and every known failure has its value | Report. Do not fit more |
| **End of the first chain** | | | |
| H6 | Platform: ten-point elements, shells, joined parts, pressure on a surface | Eardrum at rest within 2 % of the finest mesh | 3D links wait |
| H7 | Trial T14, one frequency at a time with fluid on both sides, on one slice of a real shape | FEniCSx and a second tool agree within 1 dB. Memory and time known | Compare Code_Aster and Elmer |
| H8 | Middle ear in 3D | Stays in the range of 366 ears, with values from one paper | Sweep the stiffness, and show which value matters |
| H9 | Passive cochlea in 3D | Known result of Kersten within 5 %. Human movement of shelf and membrane | Smaller elements, viscosity, then the other material set |
| H10 | Ear canal and outer ear in 3D | Within the tolerance of ITU-T P.58 | Stay with the table |
| H11 | Active cochlea in 3D, slice of the organ of Corti | Sharpness and delay better than the line model | Stays research |
| H12 | Path to the brain, two ears | Times between waves in the human range | Look for another model |
| H13 | Balance organs | Published volume at 2 degrees for each second | Later still |

H6 needs general parts of the platform, listed in [ear shapes](../references/ear-shapes.md). They also serve skin, sheets of
muscle, and joints. H1 to H5 need none of them.

## Questions for the owner

1. Is one fitted hair bundle gain acceptable? No published value fits this cochlea.
2. May the known failures be stored as expected failures?
3. Can someone get the paper of O'Connor and Puria 2008 from a library? It would settle `T` and `Z0`.
4. May shapes of different people be fitted to each other, with the error stated?
5. Does a box of formulas, as Tubelli used, count as a 3D model of our own? Until answered, we use true shapes only.
6. May we use the Antwerp shapes under their terms?
7. Is [decision 0027](../decisions/0027-solving-hearing.md) right about the tools?

## Limits

- An average adult ear. No child, no illness, except lost outer hair cells.
- Links 1 to 3 rest on human data. Links 4 and 5 rest on gerbil and guinea pig, and on fitted values.
- The threshold standard is for two ears, our model for one. No correction is made.
- The first chain has no sound through bone, no air behind the eardrum, and no ear muscles.
- No measurement exists of voltage in a human inner hair cell, or of active movement inside a living human cochlea, that we found.

## Designs

```{spec} A chain of replaceable links
:id: DES-HEAR-001
:status: proposed
:links: REQ-HEAR-001, REQ-HEAR-002

Outer ear, middle ear, cochlea, hair cell, nerve, and brain path are separate links with fixed inputs and outputs. Each can be a
table, circuit, line, or 3D study, chosen by itself.
```

```{spec} One true exchange at each join
:id: DES-HEAR-002
:status: proposed
:links: REQ-HEAR-002, REQ-RUN-001

Middle ear and cochlea are solved together. They exchange pressure and volume flow, and every spring, mass, and resistance is counted
once.
```

```{spec} The same ear in time and in frequency
:id: DES-HEAR-003
:status: proposed
:links: REQ-HEAR-001

Links 2 and 3 run one frequency at a time for maps and thresholds, and in time for level, speech, and nerve signals. At fixed gain both
give the same answer.
```

```{spec} Hair cell and nerve at each place
:id: DES-HEAR-004
:status: proposed
:links: REQ-HEAR-001, REQ-DEV-003

Points along the membrane carry one cell and three kinds of fibre. They give voltage, rate, or random spikes from a stored seed.
```

```{spec} 3D links, one frequency at a time
:id: DES-HEAR-005
:status: proposed
:links: REQ-HEAR-002, REQ-PHY-004, REQ-RUN-002

Fluid and thin solids are solved together with complex numbers. Each frequency is a job of its own, and the cost is measured on one
before the rest start.
```

```{spec} Results that say what they rest on
:id: DES-HEAR-006
:status: proposed
:links: REQ-HEAR-003

Every value carries its source, species, and range. Known failed comparisons are stored with their size, and shown beside each result
they touch.
```

```{spec} Private shapes, joined with a stated error
:id: DES-HEAR-007
:status: proposed
:links: REQ-HEAR-004, REQ-OUT-002

Ear shapes are marked private with their licence. Fitting one ear to another stores the move, the scale, and the remaining gap. Missing
parts are named, never drawn.
```

```{spec} From the nerve to the brain, and balance
:id: DES-HEAR-008
:status: proposed
:links: REQ-HEAR-001, REQ-HEAR-002

Later links take the same nerve signals to the cochlear nucleus and inferior colliculus. The balance canals are a chain of their
own that shares shapes and fluid.
```

Sources of all models, data, and shapes: [references](../references/index.md#hearing). Tests: [hearing
tests](../testing/cases/hearing.md).
