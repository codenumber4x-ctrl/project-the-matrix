# Light, cameras, and photorealistic rendering

Two jobs use the same scene:

1. **Images for people:** realistic pictures and film of the robot and its surroundings.
2. **Images for the robot:** what its own camera would record.

The first may be adjusted to look good. The second must be physically correct.

![Render page of the mockup](../../design/gui/screens/render-normal-dark.webp)

*Render page in the mockup, with sample data.*

## The equation

Light leaving a point is what it emits plus what it reflects:

```text
L_out(x, w) = L_emit(x, w) + integral of  f(x, w_in, w) L_in(x, w_in) cos(theta) dw_in
```

`f` describes the material. The renderer estimates this integral with many random light
paths. The remaining noise falls with the square root of the number of paths, so half the
noise costs four times the work.

## Simple to advanced

| Level | Method | Tool | Use |
|---|---|---|---|
| 1 | Fast shaded view | ParaView | Working |
| 2 | Soft shadows and reflections | ParaView's ray tracing | Reports |
| 3 | Full light paths, three colours | Mitsuba 3 | Realistic images and film |
| 4 | Light by wavelength | Mitsuba 3 | Robot cameras, real lamps and filters |
| 5 | With polarisation | Mitsuba 3 | Special sensors, reflections |

## What makes an image realistic

| Part | What we need |
|---|---|
| Shape | Fine surface, rounded edges, small details as textures |
| Material | Colour, roughness, metal or not, small bumps, measured data where possible |
| Light | Real lamps with strength in physical units, windows, sun and sky, or a photographed surrounding (HDR) |
| Camera | Real focal length, opening, exposure, motion blur |
| Imperfection | Dust, scratches, uneven surfaces. Dust can come from the simulation |

### Materials that need special care

| Material | Approach | Note |
|---|---|---|
| Skin and soft tissue | Light scatters inside. Modelled as a clear surface filled with a scattering medium | Mitsuba's general "principled" material does not include this, so we build it from two parts |
| Metal | Measured optical values | Simple |
| Clear plastic, glass, eye lenses | Refraction | Needs closed surfaces |
| Oil and water | Surface from the flow result, with colour by depth | Surface must be smooth |
| Smoke, dust, mist | Volume from the flow result | Uses OpenVDB or grid files, converted for Mitsuba |
| Fabric and rubber | Roughness and sheen | Measured data is best |

Textures need a flat map of the surface (UV coordinates). Scans and Z-Anatomy parts may not
have one, so the Build page can create it.

## From simulation to image

```mermaid
flowchart LR
  A[Scene in OpenUSD] --> C[Converter]
  B[Result at one time] --> C
  C --> D[Mitsuba 3 scene]
  D --> E[Light by pixel, OpenEXR]
  E --> F[Noise removal, optional]
  F --> G[Exposure and colour]
  G --> H[PNG or film]
  E --> I[Robot camera model]
```

- The image shows computed deformation, not animation made by hand.
- A caption can state the study, time, and any exaggerated movement.
- Colour maps of stress or heat can be shown on the realistic scene with their scale.

## Film

Each frame is a separate job, so a cluster can make many at once. A frame that fails is
repeated alone. Results saved at uneven times are interpolated, and the film records its
speed relative to real time. FFmpeg joins the frames, as a separate program.

## Noise removal

It makes images clean with fewer paths, but may invent or erase detail.

- **For people:** allowed, and noted in the image's record.
- **For the robot's camera and for measurements:** off, because it changes the data.

Mitsuba can use NVIDIA's denoiser. Intel's Open Image Denoise is the option to test for
other computers.

## The robot's camera

```mermaid
flowchart LR
  A[Scene light by wavelength] --> B[Window and housing]
  B --> C[Lens: shape, glass, coating, opening]
  C --> D[Light on the image chip]
  D --> E[Photons to electrons]
  E --> F[Noise and amplifier]
  F --> G[Digitiser]
  G --> H[Image to controller]
```

| Stage | Main effects |
|---|---|
| Window | Loss, reflection, dirt |
| Lens | Focus, distortion, colour error, darker corners, stray light |
| Diffraction | Blur of about `1.22 x wavelength x f-number`, added separately because rays omit it |
| Chip | Pixel size, colour filters, sensitivity by wavelength |
| Exposure | Motion blur, and skew when rows are read one after another |
| Noise | Random arrival of photons, dark current, reading noise |
| Digitiser | Limited steps, clipping |

For one pixel:

```text
electrons = efficiency x photons + dark current x time
signal    = gain x (electrons + noise), rounded and limited
photon noise = sqrt(electrons)
```

Changing the lens shape, glass, coating, or housing changes the image directly. Light
strength must be in physical units, or the noise will be wrong.

## Realism test

"Looks real" is an opinion, so we measure it. We photograph a real place, rebuild it, and
compare the two pictures.

| Level | Place | Question |
|---|---|---|
| 1 | White box with one lamp and two blocks | Is the light right? |
| 2 | Corner of a room with a few objects | Are the materials right? |
| 3 | Whole furnished room | Is it right when everything is together? |
| 4 | Part of a street by day | Is it right with sun and sky? |

```mermaid
flowchart LR
  A[Real place] --> B[Measure sizes, lamps, and surfaces]
  A --> C[Photographs, raw, several exposures]
  B --> D[Rebuild in OpenUSD]
  D --> E[Render with the same camera]
  C --> F[Compare]
  E --> F
  F --> G[Error map and numbers]
  F --> H[People guess which is real]
```

**Rules**

- A colour chart is in each scene. The camera and its lens are measured first.
- Surfaces and lamps are measured on their own, never adjusted until the picture fits.
- The render is stored before anyone compares it.
- Two photographs of the same place are compared too. No render can be expected to do better
  than that.

| Measure | What it tells | First limit |
|---|---|---|
| Brightness of plain patches | Physical correctness | Half of the patches within 10 %, and 9 of 10 within 20 % |
| Colour difference, CIEDE2000 | Visible colour error | Median of 3 or less |
| [FLIP](https://github.com/NVlabs/flip) error map | Where a person would notice a difference | At most twice that of two photographs |
| People choosing the real picture | Whether it convinces | At most 60 % correct. Guessing gives 50 % |

These limits are proposals. They can change only before a comparison is made, as
[decision 0017](../decisions/0017-tests-first.md) requires.

**For the guessing test:** 20 people see 10 pairs each, for as long as they like. They agree
beforehand, and no personal data is kept.

**What a pass means:** this kind of place, light, and material can be rendered convincingly.
It does not prove that every scene will look real.

**What we need:** a room that we may photograph, a camera that saves raw pictures, a colour
chart, and a way to measure lamp strength. FLIP is a separate program under BSD-3-Clause.

## Settings a user sees

| Guided | Full |
|---|---|
| Quality: draft, good, final | Paths per pixel, reflections, noise limit |
| Camera: view, lens, exposure | Sensor size, opening, shutter, distortion |
| Light: studio, office, daylight, custom | Each lamp's strength, spectrum, and shape |
| Output size and format | Extra layers: depth, normals, part names, motion, wavelength |

## Hardware

Mitsuba 3's fast mode needs an NVIDIA GPU, ideally of the Turing generation (2018) or newer.
Elsewhere it runs on the CPU, with the same results but slower. We found no AMD support, so
AMD users use the CPU or, if it is added, Cycles.

## Limits

- No diffraction or interference from Mitsuba 3 alone
- The rendered surface is only as correct as its material data
- Mitsuba's documentation lists no OpenUSD reader, so our converter must cover each material
  type

## Failures and what the user is told

| Problem | Message or action |
|---|---|
| Material could not be converted | Listed, and shown in a clear warning colour |
| GPU memory full | Offers smaller textures, fewer objects, or the CPU |
| Very bright isolated dots | Suggests cause and a longer render |
| Glass or skin surface not closed | Shows the hole |

## Tests

| Test | Compared with |
|---|---|
| White object in white light | Must disappear (energy is kept) |
| Lamp on a flat surface | Exact brightness with distance |
| Glass sphere | Exact refraction |
| Lens focus and distortion | Optiland and optics formulas |
| Noise against brightness | Expected curve |
| Same scene, CPU and GPU | Equal within noise |
| Standard scenes | Stored images, checked when a tool is updated |
| Real box, corner, room, and street | Photographs, in the realism test above |

## Designs

```{spec} One scene for work and final images
:id: DES-LGT-001
:status: approved
:links: REQ-VIEW-004, REQ-PHY-001

A converter turns the OpenUSD scene and the chosen result into a Mitsuba 3 scene, and lists
anything it could not convert.
```

```{spec} Camera as a chain of models
:id: DES-LGT-002
:status: approved
:links: REQ-VIEW-003, REQ-DEV-003

Window, lens, chip, and electronics are separate models. The lens comes from Optiland, or
from the user, and is applied to light computed by wavelength.
```

```{spec} Environments are physical scenes
:id: DES-ENV-001
:status: approved
:links: REQ-ENV-001, REQ-ENV-002

Each surface refers to one material that holds its mechanical, thermal, optical, and
acoustic properties. A study lists the ones it needs that are missing.
```

```{spec} Pictures and measurements kept apart
:id: DES-LGT-003
:status: approved
:links: REQ-VIEW-003, REQ-VIEW-004

Every image is marked as presentation or measurement. Noise removal and colour adjustment
are not allowed in a measurement.
```

```{spec} Realism is measured
:id: DES-LGT-005
:status: approved
:links: REQ-VIEW-005, REQ-VIEW-004

A photograph and a render of the same place are compared by brightness, colour, FLIP, and
people's guesses. The same comparison is available to users for their own places.
```

```{spec} Film on many computers
:id: DES-LGT-004
:status: approved
:links: REQ-VIEW-004, REQ-RUN-003

One job per frame, with failed frames repeated alone.
```

Sources: [Mitsuba materials](https://mitsuba.readthedocs.io/en/stable/src/generated/plugins_bsdfs.html),
[volumes](https://mitsuba.readthedocs.io/en/stable/src/generated/plugins_media.html),
[variants and hardware](https://mitsuba.readthedocs.io/en/stable/src/key_topics/variants.html),
[file formats](https://mitsuba.readthedocs.io/en/stable/src/key_topics/file_formats.html).
