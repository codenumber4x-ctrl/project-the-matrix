# Starter library

Rooms, streets, objects, and materials that are ready to use. Each looks realistic and also
has the physical values that a study needs.

It is a separate download, so the program stays small: `matrix install library`.

![Starter library window of the mockup](../../design/gui/screens/window-places-dark.webp)

*Starter library window in the mockup, with sample data.*

## What is in it

| Set | First contents | Deliverable |
|---|---|---|
| Rooms | Empty studio, office, kitchen, laboratory | D5 |
| Streets | One street block, by day and by night | D6 |
| Objects | Furniture, tools, cups, doors, lamps, road signs, vehicles | D5, D6 |
| Materials | About 40 common ones: wood, metal, glass, plastic, fabric, brick, plaster, concrete, asphalt, water, soil, and similar | D5 |
| Light | Lamps with real strength, sun and sky, photographed surroundings | D5 |
| Sounds | Voice, alarm, traffic, tools, each with its loudness at 1 m | D5 |

The two test rooms of the [realism test](light-and-rendering.md) are added once built.

## What each item must have

| Part | Needed for |
|---|---|
| Fine shape with textures | Realistic pictures |
| Simple closed shape | Contact, air, and sound |
| Real size, in metres | Everything |
| Link to one [material](materials.md) for each surface | All physics |
| Simpler versions for far away | Large scenes in the [World view](world-view.md) |
| Card with author, source, licence, and changes made | Sharing it legally |

Free models usually have only the first part. Making the rest is most of the work.

```yaml
# library/objects/oak-table/card.yaml
name: oak-table
size: [1.60 m, 0.80 m, 0.74 m]
licence: CC0-1.0
source: link-to-original
changes: [closed shape added, scaled to metres]
surfaces: {top: oak_oiled, legs: oak_oiled, screws: steel}
complete: {contact: yes, heat: yes, sound: yes, light: yes}
```

The values show the format and are not approved data.

## Where it can come from

Licences were read on 27 December 2026. Each item is still checked on its own.

| Source | Gives | Licence | Use |
|---|---|---|---|
| [Poly Haven](https://polyhaven.com/license) | Models, textures, photographed surroundings | CC0 | First choice |
| [ambientCG](https://docs.ambientcg.com/license) | Materials, photographed surroundings | CC0 | First choice |
| [RGL material database](https://rgl.epfl.ch/pages/lab/material-database) | Measured reflection by wavelength, readable by Mitsuba | CC0, unless noted | Materials for measurements |
| [refractiveindex.info](https://github.com/polyanskiy/refractiveindex.info-database) | How glass, water, and metals bend light | CC0 | Optical values |
| [Pyroomacoustics](https://github.com/LCAV/pyroomacoustics) | Table of sound absorption | MIT for the program. Origin of the values not found | Only after each origin is known |
| [Digital Production Example Library](https://dpel.aswf.io/) | Film-quality example scenes, one with a house | Its own licence, not read yet | Testing the scene converter |
| [UrbanVerse scenes](https://huggingface.co/datasets/UCLA-VAIL/UrbanVerse-Training-Scenes) | About 375 street scenes in OpenUSD, 1 TB in total | CC BY 4.0. Its objects come from another collection, not checked yet | Candidate for the street, after that check |

**Not usable:** [Caldera](https://github.com/Activision/caldera), a large OpenUSD map. Its
licence forbids commercial use.

If no street has a clear licence, we build one from CC0 parts.

## Rules

- Allowed: CC0, and CC BY with credit. Nothing non-commercial, and nothing without a
  written licence.
- CC BY-SA items stay in a pack of their own, as Z-Anatomy does.
- No real brands, faces, or readable number plates.
- Physical values come from handbooks or papers, never from how a surface looks. An unknown
  value stays marked as missing.
- Items have versions. A project keeps the version that it used.
- Users can add private items, which are left out of exports by default.

## What can go wrong

| Problem | What the user sees |
|---|---|
| No internet | The library can be installed from a file |
| A value is missing for a study | The surface and value are named before the run |
| The library is newer than the project | The project keeps its version, and an update is offered |
| Too little space | Size of each set is shown, and sets install separately |

## Designs

```{spec} Library items are complete
:id: DES-LIB-001
:status: proposed
:links: REQ-ENV-004, REQ-ENV-002

Each item has a fine shape, a simple closed shape, real size, materials, and a list of the
physics it is complete for.
```

```{spec} Every item carries its licence
:id: DES-LIB-002
:status: proposed
:links: REQ-ENV-004, REQ-OUT-003

A card records author, source, licence, and changes. Reports and exports list the credits
that are needed.
```
