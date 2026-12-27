# File formats

How shapes, robots, and environments are loaded: [importing](../components/importing.md).

Every format we plan to use, with its documentation. The reasons for the main choices are in
[projects, files, and formats](data-and-files.md). The last column is the
[roadmap](../roadmap.md) stage that first needs it.

## Shape and robot files

| Format | Files | Used for | Direction | Handled by | Documentation | Stage |
|---|---|---|---|---|---|---|
| STEP | `.step`, `.stp` | CAD | In, out | Open CASCADE | [ISO 10303-21 summary](https://www.loc.gov/preservation/digital/formats/fdd/fdd000448.shtml) | 4 |
| STL | `.stl` | Scans, printing | In, out | Our importer | [format](https://www.loc.gov/preservation/digital/formats/fdd/fdd000504.shtml) | 4 |
| OBJ | `.obj`, `.mtl` | Surfaces with textures | In, out | Our importer | [format](https://www.loc.gov/preservation/digital/formats/fdd/fdd000507.shtml) | 4 |
| PLY | `.ply` | Scans with colour | In, out | Our importer | [format](https://www.loc.gov/preservation/digital/formats/fdd/fdd000501.shtml) | 4 |
| URDF | `.urdf` | Robot links and joints | In | Our importer | [format](https://wiki.ros.org/urdf/XML) | 4 |
| IGES, BREP | `.igs`, `.brep` | Older CAD | In, out | Open CASCADE | [guide](https://dev.opencascade.org/doc/overview/html/occt_user_guides__iges.html) | 4 |
| 3MF | `.3mf` | 3D printing | In, out | Assimp, proposed | [format](https://3mf.io/spec/) | 4 |
| glTF | `.gltf`, `.glb` | Objects and whole scenes | In, out | Assimp, proposed; our exporter | [format](https://www.khronos.org/gltf/) | 4 |
| FBX | `.fbx` | Scenes from Unreal, Unity, and film tools | In, out | Assimp, proposed; or Blender | [Assimp list](https://github.com/assimp/assimp/blob/master/doc/Fileformats.md) | 7 |
| COLLADA | `.dae` | Scenes, and shapes in many URDF robots | In, out | Assimp, proposed | [format](https://www.khronos.org/collada/) | 4 |
| Alembic | `.abc` | Moving shapes from film tools | In | Blender | [site](https://www.alembic.io/) | 7 |
| BVH | `.bvh` | Recorded human movement | In | Assimp, proposed; or Blender | [Assimp list](https://github.com/assimp/assimp/blob/master/doc/Fileformats.md) | 6 |
| Blender | `.blend` | Z-Anatomy, and scenes | In, out | Blender, separate program | [manual](https://docs.blender.org/manual/en/latest/) | 4 |

## Project files

| Format | Files | Used for | Direction | Handled by | Documentation | Stage |
|---|---|---|---|---|---|---|
| YAML | `.yaml` | All settings, materials, studies | In, out | Pydantic | [YAML 1.2.2](https://yaml.org/spec/1.2.2/) | 3 |
| JSON Schema | `.json` | Rules that check the settings | Out | Pydantic | [specification](https://json-schema.org/specification) | 3 |
| OpenUSD | `.usda`, `.usdc` | Scenes | In, out | OpenUSD | [documentation](https://openusd.org/release/) | 3 |
| OpenVDB | `.vdb` | Smoke, dust | In, out | OpenVDB | [documentation](https://www.openvdb.org/documentation/) | 7 |

## Results

| Format | Files | Used for | Direction | Handled by | Documentation | Stage |
|---|---|---|---|---|---|---|
| HDF5 | `.h5` | Large results, saved states | In, out | HDF5 | [documentation](https://support.hdfgroup.org/documentation/hdf5/latest/) | 3 |
| VTKHDF | `.vtkhdf` | Results in ParaView's layout | In, out | VTK | [format](https://docs.vtk.org/en/latest/vtk_file_formats/vtkhdf_file_format/index.html) | 5 |
| CSV | `.csv` | Measurements, plots | In, out | Python | [RFC 4180](https://www.rfc-editor.org/rfc/rfc4180) | 3 |
| PDF | `.pdf` | Reports | Out | To be chosen | None yet | 5 |

## Images, film, and sound

| Format | Files | Used for | Direction | Handled by | Documentation | Stage |
|---|---|---|---|---|---|---|
| OpenEXR | `.exr` | True light values | In, out | OpenEXR | [documentation](https://openexr.com/en/latest/) | 7 |
| PNG | `.png` | Ordinary pictures | In, out | Qt | [format](https://www.w3.org/TR/png-3/) | 3 |
| MP4 | `.mp4` | Film | Out | FFmpeg, separate program | [documentation](https://ffmpeg.org/documentation.html) | 7 |
| WAV | `.wav` | Sound | In, out | libsndfile | [format](https://www.loc.gov/preservation/digital/formats/fdd/fdd000001.shtml) | 7 |
| SOFA | `.sofa` | Ear responses (AES69) | In, out | sofar | [format](https://www.sofaconventions.org/mediawiki/index.php/Files) | 7 |

## Files that belong to a solver

| Format | Files | Used for | Direction | Handled by | Documentation | Stage |
|---|---|---|---|---|---|---|
| FEBio input | `.feb` | Tissue study | Written by us | FEBio | [manuals](https://github.com/febiosoftware/FEBio/tree/develop/Documentation) | 5 |
| FEBio results | `.xplt` | Tissue results | Read by us | FEBio | [manuals](https://github.com/febiosoftware/FEBio/tree/develop/Documentation) | 5 |
| OpenFOAM case | A folder | Air, heat, dust | Both | OpenFOAM | [documentation](https://doc.openfoam.com/) | 7 |
| Kratos settings | `.json`, `.mdpa` | Structures | Both | Kratos | [documentation](https://kratosmultiphysics.github.io/Kratos/) | 8 |
| Gmsh mesh | `.msh` | Optional meshes | Both | Gmsh | [format](https://gmsh.info/doc/texinfo/gmsh.html) | 4 |
| Abaqus mesh | `.inp` | Meshes for other programs | Both | Gmsh writes, meshio reads, proposed | [Gmsh list](https://gmsh.info/doc/texinfo/gmsh.html) | 4 |
| Nastran mesh | `.bdf` | Meshes for other programs | Both | Gmsh | [Gmsh list](https://gmsh.info/doc/texinfo/gmsh.html) | 4 |
| CGNS mesh | `.cgns` | Meshes for other programs | Both | Gmsh | [Gmsh list](https://gmsh.info/doc/texinfo/gmsh.html) | 4 |
| MED mesh | `.med` | Meshes for other programs | Both | Gmsh | [Gmsh list](https://gmsh.info/doc/texinfo/gmsh.html) | 4 |
| SU2 mesh | `.su2` | Meshes for other programs | Both | Gmsh | [Gmsh list](https://gmsh.info/doc/texinfo/gmsh.html) | 4 |
| Mitsuba scene | `.xml` | Images | Written by us | Mitsuba 3 | [format](https://mitsuba.readthedocs.io/en/stable/src/key_topics/scene_format.html) | 7 |
| PFFDTD input | `.json`, `.csv`, `.h5` | Sound | Both | PFFDTD | [source](https://github.com/bsxfun/pffdtd) | 7 |
| preCICE settings | `.xml` | Coupling | Written by us | preCICE | [documentation](https://precice.org/docs.html) | 8 |

## Models, packages, and releases

| Format | Files | Used for | Direction | Handled by | Documentation | Stage |
|---|---|---|---|---|---|---|
| FMU | `.fmu` | Models from other tools | In, out | FMPy | [FMI 3.0](https://fmi-standard.org/docs/3.0.2/) | 6 |
| Environment lock | `pixi.lock` | Exact versions | Both | Pixi | [documentation](https://pixi.prefix.dev/latest/) | 3 |
| Container image | `.sif` | Engine on clusters | Out | Apptainer | [documentation](https://apptainer.org/docs/) | 8 |
| Release contents | `.spdx.json` | List of parts and licences | Out | Syft | [SPDX 3.0.1](https://spdx.github.io/spdx-spec/v3.0.1/) | 9 |

## Open points

- **FEBio:** we found its manuals but no separate document for the `.feb` and `.xplt`
  layouts. Trial T2 settles this from the manual and source code.
- **PFFDTD:** its file layout is described only in its source, so its adapter depends on a
  fixed commit.
- **STEP:** the full standard is sold by ISO. We rely on Open CASCADE and do not need it.
- Which formats the first version must import is still the owner's decision.

## Rule for every format

Each importer and exporter is tested by writing a file, reading it back, and comparing
shape, units, names, and values. Anything lost is listed for the user.
