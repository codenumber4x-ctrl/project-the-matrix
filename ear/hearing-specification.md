# Specification: human hearing test case, first build

Status: 28 December 2026. This is a proposal for the test case that decision 0026 allows. I reopened the sources for the values the first build uses. I also wrote the whole chain as a small program, ran it, and deleted it. Nothing was written to the repository.

Words used below:
- **"Own run"** means a result of my program. It is not a measurement.
- **"Reader"** means a page-reading tool gave me the number. Check it once by eye.
- **"Abstract"** means I read only the abstract.

## 1. Result in short

The chain below can be built now. It gives usable results from sound to nerve rate, but it does not pass every test.

| Link | Model | Own run against people |
|---|---|---|
| 1. Free field to eardrum | Measured standard table | It is a measurement, so there is nothing to fit |
| 2. Middle ear | Circuit of O'Connor and Puria 2008 | **Passes** at all 8 frequencies |
| 3. Cochlea | Active 1D model of Neely and Rasetshwane 2017 | Map good. Input impedance passes from 250 Hz. **Sharpness fails** at all four frequencies. **Delay fails** at 1 to 8 kHz. **Passive motion fails** |
| 4. Inner hair cell | Circuit of Verhulst, Altoe, Vasilkov 2018 | No human data exist. Animal channel values |
| 5. Synapse and nerve | Three-pool model, same paper, one correction | **Spontaneous rate and fast adaptation fail** |
| Whole chain | Hearing threshold | **Passes at 5 of 8** predicted frequencies, fails at 125, 3150, and 4000 Hz |

Only two numbers are fitted: the eardrum delay (40 microseconds) and the hair bundle gain (4.94e-3 s). Do not adjust more numbers to make failed tests pass. Store the failures as known failures.

## 2. What I refuted or corrected in the findings

1. **"The 1D cochlea has an input impedance 3 to 15 times too high."** Wrong for Neely and Rasetshwane 2017. The finding used width times height (1 mm2) as the duct area. That width is used in no equation of the paper (reader). The model fixes only pressure divided by fluid velocity. With the duct area of 6.3 mm2 at the base from the authors' 2010 model, the impedance is 0.6e10 to 4.1e10 Pa s/m3. The measured mean is 2.1e10.

   | Duct area at the join | Error to Koch 2022 (RMS) | Frequencies inside the 95 % range |
   |---|---|---|
   | 1 mm2 | 10.7 dB | 5 of 8 |
   | 2.3 mm2 | 6.2 dB | 8 of 8 |
   | 6.3 mm2 | 2.7 dB | 8 of 8 |

   Caution: 6.3 mm2 is a tuned model value. Real human ducts measure about 2.3 mm2 or less near the base (from the findings, not reopened). Treat it as a join value, not as anatomy.

2. **"Hair bundle displacement = 0.118 s times membrane velocity."** Not transferable. The paper says this factor was set so that its own cochlea has a threshold of 20 dB SPL at 1 kHz. Our cochlea needs 4.94e-3 s, which is 24 times smaller.

3. **Error in the published nerve code, copied into the findings.** The filter for relative refractory time contains a factor (1 - a) that nearly removes the effect. Equation 15 of the paper has no such factor. I tested this against random spikes at 1 kHz and 40 dB, from 10 to 50 ms:

   | Method | Spikes/s |
   |---|---|
   | Random spikes | 245.0 |
   | Corrected filter | 244.6 |
   | Filter as published (gain fitted at that time: 4.71e-3 s) | 290, against 244 for random spikes |

4. **Table 1 of Verhulst 2018 has s0 and s1 swapped.** Appendix text and code agree: s1 = 16 nm, s0 = 48 nm. Use these.

5. **The passive state of this cochlea is not a dead human ear.** Peak membrane motion divided by stapes motion is 12.9 dB at 11 kHz. The human measurement is about 32 to 33 dB (a factor of 40 to 45, reader). That is 20 dB apart.

6. **The +/-5 dB of the human cochlear impedance (Frear) is one standard deviation.** The 95 % range is about +/-10 dB.

7. **Do not use the middle ear of Liu and Neely 2010.** Its footplate is 6.25 mm2. Human values are 3.2 mm2.

8. **The free-field step was not ready to compute.** I found a complete open table for it (link 1).

9. **Ear canal tube:** confirmed. A tube without losses, closed by this circuit, peaks at 26 to 27 dB. The measured typical value is about 14 dB. The eardrum impedance of the circuit is 15 to 17 times that of the canal there. So the canal is not coupled in the first build.

10. **Confirmed by me:** all circuit values, the Koch table, the cochlea table, the hair cell values, and the threshold table.

## 3. Conventions

- SI units. Time factor exp(+i w t), w = 2 pi f.
- Level L in dB SPL gives peak pressure 20e-6 * sqrt(2) * 10^(L/20) Pa. The solver uses peak values everywhere. Ratios such as velocity per pascal are the same for peak and RMS.
- Positive pressure pushes the eardrum in. Positive stapes velocity goes into the cochlea.
- p = pressure in scala vestibuli minus scala tympani. Positive partition motion is toward scala tympani.
- Motion toward scala vestibuli excites the hair cell, hence the minus sign in link 4. This is the usual view, but I found no source that states it for this model. Reversing it changed the mean rate at 1 kHz by at most 2 spikes/s.

## 4. Link 1: free field to eardrum

**Input:** level of a sound from the front, dB SPL, listener absent. **Output:** level at the eardrum, dB SPL, then pressure in Pa.

**Equation:** L_eardrum = L_free + H(f). Interpolate H linearly in log(f).

**Values:** ITU-T P.58 (03/2023), Table 2: a head and torso made to match the median adult.

| Hz | H (dB) | tolerance | Hz | H (dB) | tolerance |
|---|---|---|---|---|---|
| 100 to 200 | 0.0 | +1.5 / -1.5 | 2000 | 12.5 | +1.5 / -4.0 |
| 250 | 0.5 | +1.5 / -2.0 | 2500 | 18.5 | +1.5 / -4.5 |
| 315 | 1.0 | +1.5 / -2.0 | 3150 | 15.5 | +5.5 / -2.5 |
| 400 | 1.5 | +1.5 / -2.0 | 4000 | 13.0 | +5.0 / -2.5 |
| 500 | 2.0 | +2.0 / -1.5 | 5000 | 11.0 | +5.0 / -3.5 |
| 630 | 2.5 | +2.0 / -1.5 | 6300 | 5.0 | +8.5 / -3.0 |
| 800 | 3.5 | +3.0 / -1.5 | 8000 | 2.0 | +9.0 / -5.0 |
| 1000 | 3.5 | +3.5 / -2.0 | 10000 | 7.0 | +3.5 / -7.5 |
| 1250 | 3.5 | +3.0 / -3.0 | 12500 | 9.0 | +5.0 / -6.0 |
| 1600 | 5.0 | +2.5 / -3.5 | 16000 | 5.5 | +8.0 / -5.0 |

Source: https://www.itu.int/rec/dologin_pub.asp?lang=e&id=T-REC-P.58-202303-I!!PDF-E&type=items

**Test:** the table is itself the measurement. A later 3D outer ear must fall inside these tolerances.

**Open conflict:** Hammershoi and Moller 1996 describe about 10 dB at 1.5 kHz in 12 people. The table gives about 4.6 dB there.

**From real shapes:** the canal of one OpenEar specimen, or a head with canal from the IHA set. The Z-Anatomy outer ear is open patches without a canal, so it cannot be used.

**Later in 3D:** Helmholtz equation in the air around head, outer ear, and canal, coupled to the eardrum.

## 5. Link 2: middle ear

**Input:** eardrum pressure p_ED (Pa). **Output:** stapes velocity v_s (m/s).

### Equations (frequency domain, s = i w)

- Zs = Afp^2 * ( Ms s + Ral + Zc + (Kal + Krw)/s )
- Zj = Rj + Kj/s ; Za = 1/(1/Zs + 1/Zj)
- Zb = Mi s + Za ; Zm = Rmi + Kmi/s ; Z2 = 1/(1/Zb + 1/Zm)
- Zoc = ( Mm s + Rm + Km/s + Z2/N^2 ) / Atm^2
- U = p_ED / ( Zoc cosh(sT) + Z0 sinh(sT) )
- v_umbo = U/Atm ; v_incus = (v_umbo/N) Zm/(Zm + Zb) ; v_s = v_incus Zj/(Zj + Zs)

**Zc is the input impedance of link 3.** It replaces the resistor Rc = 1.99e10 Pa s/m3. Keep Krw. Never use both Zc and Rc.

### Equations (time domain, used with the active cochlea)

- Line: fL(t) = p_ED(t) - bR(t-T) ; fR(t) = fL(t-T) ; bR = fR - Z0 Atm v_u ; PR = 2 fR - Z0 Atm v_u
- Fm = Kmi (x_u/N - x_i) + Rmi (v_u/N - v_i) ; Fj = Kj (x_i - x_s) + Rj (v_i - v_s)
- Mm dv_u/dt = Atm PR - Rm v_u - Km x_u - Fm/N
- Mi dv_i/dt = Fm - Fj
- Afp^2 Ms dv_s/dt = Fr - Afp p(0) ; Fr = Fj - Afp^2 ( Ral v_s + (Kal + Krw) x_s )

### Values

Human, data set C, mean of all human ears measured.

| Symbol | Meaning | Value |
|---|---|---|
| Atm | eardrum area | 6.0e-5 m2 |
| Afp | footplate area | 3.14e-6 m2 |
| N | lever ratio | 1.3 |
| Mm, Rm, Km | malleus | 3.24e-6 kg, 0.140 N s/m, 504 N/m |
| Mi | incus | 7.30e-6 kg |
| Rmi, Kmi | malleus-incus joint | 4.56e-2 N s/m, 1.46e3 N/m |
| Rj, Kj | incus-stapes joint | 3.04e-2 N s/m, 1.00e4 N/m |
| Ms | stapes | 3.55e5 kg/m4 |
| Ral, Kal | ring ligament of stapes | 1.0e10 Pa s/m3, 0.81e14 Pa/m3 |
| Krw | round window | 0.30e14 Pa/m3 |
| Z0 | eardrum line | 1.05e8 Pa s/m3 |
| T | eardrum delay | 40e-6 s, **fitted, not published** |

**Sources**
- All except Z0 and T: thesis of Heslinga 2013, Appendix C. Its Figure 5.1 shows the original circuit, which I checked against the equations. https://fse.studenttheses.ub.rug.nl/11566/1/Oscar_Heslinga_2013_TWM.pdf
- Second source: Guan 2025, Table 1, https://pmc.ncbi.nlm.nih.gov/articles/PMC12304123/ . Its converted values match, and imply Afp = 3.14e-6, although its text says 3.2e-6.
- Z0: from Guan only (Z0 Atm^2/2 = 0.189 N s/m).
- T: fitted with the resistor Rc in place, then frozen. After joining the cochlea, 20 microseconds would fit better (2.1 against 2.7 dB). Do not refit.
- The thesis also gives an eardrum mass and stiffness. They are its own guesses. Do not use them.

### Tests

**Main test:** stapes velocity per pascal, 366 human temporal bones (Koch 2022, Table 2, https://pmc.ncbi.nlm.nih.gov/articles/PMC9568555/). Limit: the published range that holds 95 % of ears.

| Hz | mean, dB re 1 um/s/Pa | limit | own run | result |
|---|---|---|---|---|
| 125 | 26.3 | 14.7 to 38.0 | 27.5 | pass |
| 250 | 29.7 | 17.8 to 41.6 | 34.1 | pass |
| 500 | 36.8 | 24.1 to 49.4 | 40.9 | pass |
| 1000 | 41.6 | 31.3 to 52.0 | 42.7 | pass |
| 2000 | 36.3 | 24.0 to 48.7 | 36.0 | pass |
| 3000 | 32.3 | 17.4 to 47.1 | 29.6 | pass |
| 4000 | 30.2 | 12.0 to 48.4 | 26.4 | pass |
| 6000 | 24.4 | 6.0 to 42.9 | 25.1 | pass |

This test is not fully independent, because T was fitted to the same means.

**Independent tests**

| Quantity | Measured | Own run |
|---|---|---|
| Peak of pressure across the partition per eardrum pressure, near 1 kHz | 10 to 28 dB between ears (Nakajima 2009, PMC2644388, reader) | 20.3 dB, pass |
| Peak of scala vestibuli pressure gain | about 20 dB (same) and 23.5 dB at 1.2 kHz (Aibara 2001, abstract) | 19.4 dB at 1.2 kHz. Report only |
| Delay above 1 kHz | about 83 us (Nakajima, abstract), no spread | 91 us. Report only |
| Round window volume motion, below 1 kHz | 6.8e-5 mm3/Pa (Kringlebotn 1985, abstract), no spread | 9.4e-5, 1.0e-4, 1.1e-4, 6.8e-5 at 125, 250, 500, 1000 Hz. Report only |

**Do not test the cut joint yet.** People lose 30 to 50 dB. The circuit loses more than 110 dB, because sound through the middle ear air is not in it.

**From real shapes:** use areas and lever arms only for comparison. Do not put one measured area into the circuit alone, because all fitted values belong together.

**Later in 3D:** eardrum as a shell, bones as solids, ligaments, cavity air. Start from Ebrahimian 2023 (PMC10163043, not reopened by me). Its load on the footplate becomes Zc of link 3.

## 6. Link 3: cochlea

**Input:** stapes velocity. **Output:** shear motion between hair bundle root and tip, x_c(x,t), in metres, and p(0) back to the stapes.

### Equations

- Fluid: d2p/dx2 = (2 rho/H) b d2x1/dt2
- m1 x1'' = p - c1 x1' - k1 x1 - c3 x_c' - k3 x_c + g k4 x_c
- m2 x2'' = c3 x_c' + k3 x_c - c2 x2' - k2 x2 ; x_c = x1 - x2
- Outer hair cell gain: g = 1 for |x_c| <= dm ; g = 1/(1 + a ln(|x_c|/dm)) above. The absolute value is our reading.
- Base: dp/dx = -2 rho (Afp/A0) dv_s/dt. Apex: p(L) = 0.
- Frequency form: Z1 = m1 s + c1 + k1/s, same for Z2 ; Z3 = c3 + k3/s ; Z4 = k4/s ; Hc = Z2/(Z2+Z3) ; Zp = (Z1 + (Z3 - g Z4) Hc)/b ; p'' = (2 rho s/(H Zp)) p ; Zc = p(0)/(v_fluid A0)

### Values

SI. xc = distance from the base in cm. X = xc (1 + (0.234 xc)^6).

| | Value | | Value |
|---|---|---|---|
| k1 | 2.394e9 exp(-2.666 X) N/m3 | k3 | 3.151e9 exp(-2.909 X) N/m3 |
| c1 | 8714 exp(-1.394 X) N s/m3 | c3 | 10.49 exp(-0.103 X) N s/m3 |
| m1 | 0.07417 exp(-0.063 X) kg/m2 | k4 | 4.045e9 exp(-2.795 X) N/m3 |
| k2 | 3.036e9 exp(-3.476 X) N/m3 | c4 | 0 |
| c2 | 19790 exp(-1.247 X) N s/m3 | H | 1.0e-3 exp(-0.4 xc) m |
| m2 | 0.3417 exp(-0.083 X) kg/m2 | b | 0.05 |
| L | 0.035 m | rho | 1000 kg/m3 |
| a | 0.05 | dm | 6e-11 m |
| **A0** | **6.3e-6 m2** | | |

**Sources**
- Neely and Rasetshwane 2017, Table I, https://pmc.ncbi.nlm.nih.gov/articles/PMC6578578/ (reader, converted from cgs).
- The table prints k4 without X. With X, every peak falls on the known map, so this is a misprint.
- A0: Liu and Neely 2010, Table 1, area at the base, https://pmc.ncbi.nlm.nih.gov/articles/PMC2865700/ (reader). The authors state that these values were tuned.
- The apex condition is not in the paper. A closed end instead gave the same result at 125 Hz.

### Numerical solution

- **Frequency domain** (fixed g): 3501 points, second-order differences, one three-diagonal solve per frequency. From 701 to 3501 points the peak changes by less than 0.1 dB.
- **Time domain:**
  1. 701 points, D = L/700, step 2 microseconds, Heun method (two evaluations per step). T is 20 steps.
  2. In each evaluation, collect all non-pressure forces on m1 as R(x).
  3. With q = 2 rho b/(H m1), solve p[n-1] - (2 + q D^2) p[n] + p[n+1] = -q D^2 R[n].
  4. First row, with Q = 2 rho/(A0 Afp Ms): 2 p[1] - (2 + q D^2 + 2 D Q Afp) p[0] = -q D^2 R[0] - 2 D Q Fr.
  5. Last row: p = 0. Then x1'' = (p - R)/m1.
- The matrix never changes, so factor it once.
- Time and frequency solutions agree within 0.3 dB (0.01 dB in most cases). At 1 and 4 kHz, a finer grid changes the shear by at most 0.01 dB, and half the step by at most 0.2 dB.
- Speed: 0.27 s of sound took about 3 s on one core.

### Reference values for the program (g = 1, 1 Pa at the eardrum)

| Hz | v_s phase (cycles) | Zc (1e10 Pa s/m3), angle | peak shear (um) | at (mm) |
|---|---|---|---|---|
| 125 | 0.220 | 0.623, 66 deg | 2.10 | 31.28 |
| 250 | 0.183 | 1.03, 60 deg | 3.65 | 28.60 |
| 500 | 0.080 | 1.63, 53 deg | 6.54 | 25.19 |
| 1000 | -0.129 | 2.43, 44 deg | 6.38 | 21.05 |
| 2000 | -0.354 | 3.28, 33 deg | 2.21 | 16.42 |
| 4000 | -0.475 | 3.90, 23 deg | 0.484 | 11.61 |
| 8000 | 0.247 | 4.13, 17 deg | 0.122 | 6.80 |

Shear at the matching place (um/Pa) with g = 1 and g = 0: 250 Hz 3.56 and 0.153; 1000 Hz 6.27 and 0.0896.

### Tests

**Place map** f = 165.4 (10^(2.1(1 - x/L)) - 0.88) Hz (Greenwood). Own run: within 0.1 mm from 125 Hz to 8 kHz. This checks the program only, because the model was built to follow a human map. The 1990 paper was not opened.

**Input impedance** against Frear et al. (Table 2, 100 to 2000 Hz, https://pmc.ncbi.nlm.nih.gov/articles/PMC6923800/): 3.04e10 Pa s/m3 in parallel with i w 6.46e7. Limit +/-9.8 dB (1.96 SD of 5 dB).

| Hz | 125 | 250 | 500 | 1000 | 2000 |
|---|---|---|---|---|---|
| difference (dB) | -12.4 | -9.1 | -5.3 | -1.9 | +0.7 |
| result | **fail** | pass | pass | pass | pass |

**Sharpness QERB** of membrane velocity at g = 1, and **delay** at 40 dB, against Shera 2002 (PMC122516, reader). The limits use the printed uncertainties. Their kind (standard error or other) is unverified.

| Hz | QERB limit | own run | delay limit (ms) | own run |
|---|---|---|---|---|
| 1000 | 11.7 to 13.7 | 10.7 **fail** | 4.9 to 6.1 | 2.55 **fail** |
| 2000 | 13.8 to 17.6 | 18.6 **fail** | 3.0 to 4.1 | 1.55 **fail** |
| 4000 | 16.3 to 22.6 | 35.7 **fail** | 1.9 to 2.8 | 1.15 **fail** |
| 8000 | 19.3 to 29.0 | 44.7 **fail** | 1.1 to 1.9 | 0.95 **fail** |

The long human delays are disputed. They come from sounds sent back by the ear.

**Onset delay inside human cochleas** (Polak 2022, 16 people with implants and hearing loss, about 101 to 115 dB HL, https://pmc.ncbi.nlm.nih.gov/articles/PMC8946056/). Limit: mean +/-1.96 SD. Own run: same tone pips, 110 dB, onset at 10 % of maximum.

| Hz | measured (ms) | limit | passive, g = 0 | with g by level |
|---|---|---|---|---|
| 250 | 4.85 | 3.79 to 5.91 | 4.82 pass | 6.01 fail |
| 500 | 3.16 | 2.32 to 4.00 | 2.65 pass | 3.36 pass |
| 1000 | 2.19 | 1.37 to 3.01 | 1.42 pass | 1.77 pass |
| 2000 | 1.32 | 0.89 to 1.75 | 0.72 fail | 0.87 fail |
| 4000 | 1.09 | 0.84 to 1.34 | 0.36 fail | 0.43 fail |

**From real shapes:** the Z-Anatomy cochlea has a tube for only 0.66 turns, so it gives no usable duct. The Kersten 2024 human inner ear (CC BY 4.0, https://doi.org/10.5281/zenodo.13897017) has separate ducts and a partition, according to the findings. I confirmed only its licence. Do not feed its areas into this 1D model. The parts were tuned together.

**Later in 3D:** Tubelli et al. 2025 (PMC12411332), where bony shelf, bridge, and membrane all move. This is the correct target for the passive test that fails here. Its preprint prints a shear modulus of 0.33 MPa for two directions, which breaks its own rule of E/3.

## 7. Link 4: inner hair cell

**Input:** x_c' at one place (m/s). **Output:** cell voltage V (V).

### Equations

- u = -Gu dx_c/dt
- m_inf = 1/(1 + exp((x0-u)/s0) (1 + exp((x0-u)/s1)))
- tau_m dm/dt = m_inf - m
- k_inf(V) = 1/(1 + exp(-(V - V05)/sk)) ; tau_f dnf/dt = k_inf - nf ; tau_s dns/dt = k_inf - ns
- Cm dV/dt = -[ Gmax m (V - EP) + GK nf (V - Ef) + GK ns (V - Es) ]

### Values

| Symbol | Value | Animal or origin |
|---|---|---|
| Cm | 12.5 pF | gerbil |
| EP | 90 mV | model value |
| Gmax | 30 nS | gerbil |
| x0, s1, s0 | 20, 16, 48 nm | s1 gerbil. s0 = 3 s1 and x0 set by the authors |
| tau_m | 50 us | Kennedy 2003, animal not checked |
| GK (fast and slow, each) | 230 nS | gerbil |
| V05, sk | -31, 10.5 mV | gerbil |
| Ef, Es | -71, -78 mV | guinea pig |
| tau_f, tau_s | 0.3, 8 ms | guinea pig |
| **Gu** | **4.94e-3 s** | **fitted by me at 1 kHz** |

Source: Verhulst, Altoe, Vasilkov 2018, Table 1 and equations A1 to A4, seen in the PDF, https://acris.aalto.fi/ws/portalfiles/portal/18126832/verhulst_et_al1_s2.0_S0378595517303477_main.pdf . Their code forbids passing on. Write our own.

**Why velocity and not displacement:** both papers drive this cell with velocity. With displacement, predicted thresholds are 15 dB too high at 2 kHz and 32 dB at 3150 Hz.

**How Gu is found:** one number, set so that a fibre of high spontaneous rate gains 20 spikes/s at the human threshold at 1 kHz (2.4 + 3.5 = 5.9 dB at the eardrum), averaged from 5 to 55 ms after tone onset. A limit of 10 spikes/s gives 3.52e-3 s, and all other thresholds move by at most 0.4 dB.

**Independent check:** the bundle then moves 5.4 nm at threshold. Altoe 2017 names about 4 nm as the smallest useful movement.

**Numerical solution:** step 10 microseconds, exponential Euler. With a 2.5 microsecond step the voltage changes by 0.01 mV at most.

**Reference values:** rest -57.66 mV ; open at rest 0.128 ; limits -74.5 and -41.8 mV. For a 50 nm sine:

| Hz | AC amplitude (mV) | mean shift (mV) |
|---|---|---|
| 300 | 18.1 | -1.8 |
| 1000 | 14.4 | 1.2 |
| 4000 | 2.8 | 4.1 |

**Human measurement:** none exists for this cell. Report only, against guinea pig: mean shift up to 27 mV at about 100 dB (abstract). Own run: 4.7 mV at 80 dB and 1 kHz.

**Valid range:** the bundle would move 177 nm at 50 dB and 3.3 micrometres at 80 dB (eardrum level, 1 kHz). That is not realistic. Above about 45 dB, use only the saturated voltage, not the bundle motion.

**From real shapes:** nothing. No open shape of hair cells exists. They are points along the membrane.

**Later in 3D:** a cross-section of the organ of Corti with fluid under the tectorial membrane. It would replace Gu by physics.

## 8. Link 5: synapse and nerve

**Input:** V. **Output:** spikes per second per fibre, and spike times if wanted.

### Equations

- V_half = s ln((kmax - kSR)/kSR) + V_rest. Use our own rest value, -57.66 mV.
- n_inf = sqrt(1/(1 + exp(-(V - V_half)/s))) ; tau_Ca dn/dt = n_inf - n
- Release: y = kmax n^2 q/M_rest. The paper omits M_rest. The code has it, and the units need it.
- r = aq max(l/Lp - q/M, 0) ; dq/dt = r - y ; dl/dt = al (1 - l/Lp) - r
- Start: l = Lp (1 - kSR/al) ; M_rest = q = M (l/Lp - kSR/aq)
- Firing per step: P = (A - R) y dt. A = share of fibres that did not fire in the last ta.
- **R[n+1] = exp(-dt/ta) R[n] + (share that fired ta ago).** No factor (1 - a).
- Spike times: release at random with rate y. Accept a spike if the fibre is ready. Not ready for 0.6 ms plus a random exponential time with mean 0.6 ms.

### Values

Same source, Table 1.

| Symbol | Value |
|---|---|
| kmax, low / medium / high fibres | 800 / 1000 / 3000 per s |
| kSR, low / medium / high | 1 / 10 / 70 per s |
| s, tau_Ca | 1.5 mV, 0.2 ms (gerbil) |
| al, aq | 300, 700 per s (the code has 220 for al. Use 300) |
| Lp, M | 60, 14 vesicles |
| ta | 0.6 ms |
| fibres per place, high / medium / low | 13 / 3 / 3 |

**Numerical solution:** step 10 microseconds, explicit. A step of 4 microseconds changes the rate by less than 0.1 %.

**Reference values:** rate without sound 64.6 / 9.9 / 1.0 spikes/s (high / medium / low). Steady rate at V_rest + 15 mV: 164 / 150 / 145. The paper aims at 220 for the steady rate.

**Tones at 1 kHz, eardrum level, mean from 10 to 50 ms (spikes/s):**

| dB | 0 | 6 | 10 | 20 | 30 | 40 | 60 |
|---|---|---|---|---|---|---|---|
| high | 74 | 85 | 100 | 184 | 236 | 242 | 249 |
| medium | 12 | 14 | 18 | 54 | 131 | 153 | 175 |
| low | 1 | 1 | 2 | 8 | 71 | 112 | 141 |

### Human tests

Huet 2022, 8 patients, near 4 kHz, derived with a gerbil model, PMC8936603 (reader). Limits assume the printed +/- is a standard error, so SD = error times sqrt(8).

| Quantity | Measured | Limit | Own run | Result |
|---|---|---|---|---|
| Mean spontaneous rate | 22 +/- 3 spikes/s | 5 to 39 | 46 | **fail** |
| Fast adaptation time | 2.7 +/- 0.07 ms | 2.3 to 3.1 ms | 4.2 ms at 40 dB, 3.2 ms at 60 dB | **fail** |

**Phase locking:** report only. Human limit 3.3 kHz by an indirect method (from the findings, I did not find the number in the text I reopened). Own run at 40 dB, high fibres: 0.66 at 1 kHz, 0.38 at 2 kHz, 0.20 at 3 kHz, 0.10 at 4 kHz.

**From real shapes:** only the path of the cochlear nerve, for a later delay. **Later:** the random synapse of Bruce 2018, and nerve fibres with their own membrane equations.

## 9. Test of the whole chain: hearing threshold

Limit: ISO 389-7:2005 median +/-1.96 SD. The SD per frequency is in ISO 28961:2012, Table 1. Both tables are in the free previews:
- https://cdn.standards.iteh.ai/samples/38976/a4433cb387fd4dcfa10bedde21963364/ISO-389-7-2005.pdf
- https://cdn.standards.iteh.ai/samples/45104/98d077d0f9b9447990c23ee218de6080/ISO-28961-2012.pdf

| Hz | ISO median (dB SPL) | SD (dB) | limit (dB) | model minus ISO (dB) | result |
|---|---|---|---|---|---|
| 125 | 22.1 | 3.79 | 7.4 | +9.3 | **fail** |
| 250 | 11.4 | 3.84 | 7.5 | +6.8 | pass |
| 500 | 4.4 | 3.54 | 6.9 | +1.0 | pass |
| 1000 | 2.4 | 4.29 | not a test | 0, fitted | - |
| 2000 | -1.3 | 5.09 | 10.0 | +4.0 | pass |
| 3150 | -6.0 | 4.89 | 9.6 | +11.8 | **fail** |
| 4000 | -5.4 | 4.86 | 9.5 | +15.5 | **fail** |
| 6300 | 6.0 | 5.38 | 10.5 | +10.2 | pass, just |
| 8000 | 12.6 | 5.75 | 11.3 | +7.3 | pass |

- Rounding error is about 1 dB, because levels were 5 dB apart. So 6300 Hz is not safe.
- ISO is for both ears, the model for one ear. No correction was made.
- The standards are under copyright. Store the source address, and check before storing full tables in the open repository.

## 10. Do the parts fit each other?

| Join | Values found | Decision |
|---|---|---|
| Eardrum area | circuit 60 mm2 ; mean of 221 ears 63.1 mm2 (from findings) ; our Z-Anatomy shape 83.7 mm2 | Keep 60 in the circuit. The shape is too large |
| Footplate area | circuit 3.14 ; measurements use 3.2 and 3.22 ; our shape 3.73 ; Liu and Neely 6.25 mm2 | Keep 3.14 in links 2 and 3 |
| Stapes to fluid | area ratio 3.14/6.3 = 0.50 | Volume flow is conserved. Never set fluid velocity equal to stapes velocity |
| Round window | in link 2 as Krw ; link 3 has only the pressure difference | Counted once |
| Cochlear load | Rc in link 2, Zc in link 3 | Use Zc only |
| Rest voltage | -57.66 mV solved ; -57.03 mV in their code | Use -57.66 in links 4 and 5 |
| Animal values | links 1, 2, and 3 human ; links 4 and 5 gerbil, guinea pig, and fitted | Say so in every result |

## 11. Order of work

1. Link 2 with resistor Rc. Error to the Koch means with T = 40 us: 1.60 dB RMS.
2. Link 3 in the frequency domain. Match the reference table.
3. Join 2 and 3 in frequency, then in time. Agreement within 0.3 dB at fixed g.
4. Link 4, then link 5, each with its reference values. Compare the rate with 20,000 random fibres.
5. Fit Gu once at 1 kHz and freeze it. Run the threshold test.
6. Record each failure above as a known failure with its value. A change that alters it must be noticed.
7. Then replace one link at a time by 3D: middle ear first, passive cochlea second.

The first build needs no shapes. All numbers are published or fitted as stated, so it can run without the private ear files.

## 12. What I could not verify

- The original paper of O'Connor and Puria 2008. The delay T is unknown to us. A library copy would settle T and Z0.
- Values marked "reader": the cochlea table, A0, and the Shera, Huet, Nakajima, and Tubelli 2025 numbers.
- The apex condition and the sign of excitation in the cochlea model.
- Any human measurement of hair cell voltage or bundle movement.
- Why the model fails at 3 to 4 kHz. Its low stapes velocity there explains about 3 to 4 dB at most. The authors also report thresholds that are too high from 4 kHz up.
- The latency of brain stem responses against level. I found no open formula or spread, so there is no test.
- The conflict of about 5 dB at 1.5 kHz in link 1.
- Not reopened, taken from the findings: material tables for 3D, shape contents and sizes, De Greef and IHA terms, duct areas, and the 221-ear mean. I confirmed the CC BY 4.0 licence only for the Kersten and OpenEar records.

## 13. Questions for the owner

1. Is one fitted hair bundle gain acceptable for the first build? No published value fits this cochlea.
2. May the known failures be stored as expected failures?
3. Can someone obtain the O'Connor and Puria 2008 paper from a library?
4. The shapes of the 3D stage come from different people, for example OpenEar and Kersten. May they be fitted to each other, with the error stated?