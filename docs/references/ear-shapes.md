# Ear shapes

What Z-Anatomy holds of the ear, how true it is to a human ear, and what a first study of the eardrum gave.
Measured on 28 December 2026, in millimetres unless stated.

```{warning}
The inner ear is for non-commercial use only. All shapes, meshes, and results made from it stay private and out of this
repository, as [decision 0026](../decisions/0026-inner-ear-as-a-test-case.md) says.
```

**To settle:** the hammer, anvil, and stirrup are also among the body parts in `.anatomy/z-anatomy` and in the private
dataset of body cases, marked CC BY-SA. That was done before the decision, which keeps them apart. They have not
been moved, because the count of 959 parts and all fingerprints would change.

## Repeat it

```bash
bash packaging/anatomy/fetch_ear.sh                                      # 74 parts, to .anatomy/ear
pixi run matrix-python examples/measure_ear.py right                     # the tables below, about a minute
pixi run matrix-python examples/mesh_ear.py .anatomy/ear-cases 2         # stored cases, about 3 minutes
pixi run matrix-python examples/press_eardrum.py runs/eardrum 0.2        # the study, about a minute
```

## What is there

| Group | Parts on each side |
|---|---|
| Outer ear | 21 patches of skin. 19 are open sheets, two are closed |
| Middle ear | Eardrum, hammer, anvil, stirrup, auditory tube |
| Inner ear | Cochlea, and vestibule with the three canals. Outer walls only |
| Bone | Temporal bone |
| Nerve | Cochlear, vestibular, and vestibulocochlear nerve |
| Brain | Front and back cochlear nucleus, inferior colliculus, medial geniculate body, transverse temporal gyri |

**Not there:** the ear canal, ligaments, muscles, and joints of the small bones, the round window, all membranes in the
cochlea, the organ of Corti, the hair cells, the superior olive, and the lateral lemniscus. We do not draw them.

## Compared with human ears

"Spread" is the mean minus and plus two standard deviations, unless a note says otherwise.

| Measured | Atlas | Human | Source |
|---|---|---|---|
| Outer ear, height | 63.7 | 53.3 to 70.3 | [Bozkır 2006](https://doi.org/10.1007/s00266-005-6095-1), 341 people |
| Eardrum, area of one side | **83.7 mm²** | 65.4 mm², one ear | [Decraemer and Funnell 2008](https://earlet.biomed.mcgill.ca/~funnell/AudiLab/decraemer_funnell_2008.pdf) |
| Eardrum, depth of the cone | 1.53 | 1.74, one ear | The same |
| Eardrum, mean thickness | 0.095 | 0.078 to 0.099, five ears | [Van der Jeught 2013](https://doi.org/10.1007/s10162-013-0394-z) |
| Hammer, length | 8.63 | 7.41 to 8.89 | [Péus 2020](https://doi.org/10.1007/s00359-020-01430-w), tables 1 to 4 |
| Hammer, volume | 15.3 mm³ | 8.7 to 16.7 mm³ | The same |
| Hammer, mass at 2390 kg/m³ | 36.6 mg | 21.1 to 39.5 mg | The same |
| Anvil, volume | 18.8 mm³ | 9.8 to 19.8 mm³ | The same |
| Anvil, mass at 2150 kg/m³ | 40.3 mg | 20.2 to 43.8 mg | The same |
| Stirrup, height | **4.01** | 2.86 to 3.70 | The same |
| Stirrup, volume | **2.44 mm³** | 0.95 to 1.91 mm³ | The same |
| Stirrup, mass at 2240 kg/m³ | **5.5 mg** | 3.2 mg, mean | The same |
| Footplate, length and width | 2.99 and **1.71** | 2.49 to 3.13, and 1.05 to 1.49 | The same |
| Footplate, area | **3.73 mm²** | 2.37 to 3.69 mm² | The same |
| Lever arms of hammer and anvil | 5.26 and 4.24, ratio 1.24 | Ratio 1.25 | The same |
| Auditory tube, length | **24.4** | 34.5 to 47.2, all of 254 ears | [Janzen-Senn 2020](https://doi.org/10.1371/journal.pone.0232655) |
| Cochlea, height | 4.59 | 3.52 to 4.62, all of 100 ears | [Agrawal 2026](https://doi.org/10.1111/joa.70175) |
| Cochlea, widest place across | **10.9** | 8.5 to 10.5, all of 100 ears | The same |
| Cochlea, turns with a wall of their own | **0.7** | 2.33 to 3.14, all of 100 ears | The same |

Bold values are outside the human range, or far from the one ear that was measured. The lever arms are measured from
a line through the front process of the hammer and the short tip of the anvil. The source gives the ratio only, not
how it was measured. Left and right are mirror images.

## Where the atlas is not true to life

- **The cochlea has less than one turn that is a tube.** Its middle line is 15.7 mm long. Above that, everything is one
  hollow dome with a groove on the outside. The outer wall of a real one is 37.2 to 48.1 mm long. It cannot
  give a map of tones without another source.
- **The temporal bone is solid.** It has no middle-ear space, no ear canal, and no hole for the cochlea. The hammer,
  anvil, and stirrup lie inside the bone, all but 8 % of the hammer. So does nearly all of the inner ear.
- The stirrup is too large in all directions but the length of its footplate, and weighs 1.7 times too much.
- The eardrum has a true mean thickness, but the same nearly everywhere. A real one is 0.05 to 0.07 in the middle and
  0.10 to 0.12 near the rim and the hammer. It is about a quarter too large, and has no softer upper part.
- The right cochlear nerve is a detailed mesh that fans out into the cochlea. The left one is a plain tube.
- The nerve ends 11.9 before the front cochlear nucleus.

## Neighbours

| Pair | Smallest gap | Overlap |
|---|---|---|
| Eardrum and hammer | 0.011 | None. They must be joined for a study |
| Hammer and anvil | 0.087 | None |
| Anvil and stirrup | They touch | None |
| Stirrup and vestibule | They touch | 0.17 mm³. The footplate sits in an opening, the oval window |
| Vestibule and cochlea | They share one rim of 40 points | None |
| Cochlea and its nerve | They touch | 1.0 mm³ |

The cochlea also has a small hole of 12 edges near its top.

## Meshes

Of 74 parts, 36 have a mesh and 38 are open patches of skin. Grades use shares of a part's diagonal, because
the parts are small.

| Grade | Parts, both sides | Meaning |
|---|---|---|
| Good | 24 | Skin moved at most 0.5 % of the diagonal, volume changed at most 1 % |
| Filled | 4 | Cochlea and vestibule. The mesher closed their openings with a skin of its own |
| Joined | 8 | Temporal bone, two nerves, inferior colliculus. Drawn as pieces that overlap. The mesh joins them |

## First study: a quiet sound on the eardrum

A pressure of 0.02 Pa, 60 dB, stands on the ear-canal side of the right eardrum, and its rim is held. The stiffness is 10 and
40 MPa, which [De Greef 2014](https://doi.org/10.1016/j.heares.2014.03.002) fitted to two human eardrums at 70 Hz, with a
Poisson's ratio of 0.3. A hammer cannot be joined yet, so there are two runs that a real ear should lie between: no hammer,
and a hammer that does not move at all.

Largest movement in nanometres for each pascal:

| Elements | No hammer, 10 MPa | 40 MPa | Fixed hammer, 10 MPa | 40 MPa |
|---|---|---|---|---|
| 15,153, with four corners | 542 | 136 | 205 | 51 |
| 121,224, the same cut in eight | 743 | 186 | 263 | 66 |
| 969,792, cut in eight again | 916 | 229 | 314 | 79 |
| 46,280 with ten points, in FEBio by hand | 1117 | 279 | 376 | 94 |

**Measured:** about 100 nm for each pascal at 500 Hz, at the place that moves most, in [one of three human
ears](https://doi.org/10.1016/j.heares.2009.12.024) with all small bones in place.

- The measured value lies between the two runs, near the fixed hammer with 40 MPa. That is a sign that the
  shape and the forces are right. It is not a proof: the runs span a factor of twelve.
- **The platform's own result is not finished.** Elements with four corners are far too stiff in so thin a sheet. Even
  969,792 of them move 16 to 18 % less than elements with ten points, which no longer change with size: 15,153
  of those gave 1115 and 379.
- The volume swept is 1.6 to 30 mm³ for each kilopascal, and 1.9 to 37 with ten points. Three human ears gave
  about 0.2 GΩ at 200 Hz ([Cheng 2013](https://doi.org/10.1121/1.4773263)), which we turn into 4.0 mm³.
- The forces balance to better than one part in ten million.

## What the platform lacks for hearing

| Missing | Why it matters here |
|---|---|
| Elements with ten points, or shells | 969,792 elements are still 16 to 18 % too stiff |
| Vibration: mass, damping, one frequency at a time | Sound swings. Above about 1 kHz a pressure that stands still says nothing |
| Several parts in one solve, joined or in contact, each with its own material | The chain from eardrum to stirrup |
| Pressure on a surface, and regions chosen on a surface | A study file cannot describe this study. The script makes forces point by point |
| Springs and thin ligaments | They hold the small bones. The atlas has none |
| Fluid coupled to a solid, and air | Ear canal, middle ear, and cochlea |
| A stiffness that differs along and across the fibres | The eardrum has fibres in two directions |
| Cutting one shape out of another | To make room in the temporal bone |
