# Renderer features

Produced from Mitsuba 3.10.0 and Blender 5.3.0 themselves. Do not edit by hand. How these are
reached is in [controlling every tool](../components/tool-control.md).

## Mitsuba parts

104 parts. Each is one kind of thing that a scene may contain, with its own settings.

| Group | Parts |
|---|---|
| Materials | `blendbsdf`, `bumpmap`, `conductor`, `dielectric`, `diffuse`, `hair`, `mask`, `measured`, `measured_polarized`, `normalmap`, `null`, `plastic`, `polarizer`, `pplastic`, `principled`, `principledthin`, `retarder`, `roughconductor`, `roughdielectric`, `roughplastic`, `thindielectric`, `twosided`, `circular` |
| Lights | `area`, `constant`, `directional`, `directionalarea`, `envmap`, `point`, `projector`, `spot`, `sunsky`, `timed_sunsky`, `blackbody`, `d65` |
| Cameras and light meters | `perspective`, `thinlens`, `orthographic`, `distant`, `radiancemeter`, `irradiancemeter`, `batch` |
| Shapes | `bsplinecurve`, `linearcurve`, `cube`, `cylinder`, `disk`, `ellipsoids`, `ellipsoidsmesh`, `instance`, `merge`, `obj`, `ply`, `rectangle`, `sdfgrid`, `serialized`, `shapegroup`, `sphere` |
| Ways to trace light | `path`, `direct`, `ptracer`, `volpath`, `volpathmis`, `aov`, `depth`, `moment`, `stokes` |
| Smoke, fog, and tissue | `heterogeneous`, `homogeneous`, `blendphase`, `hg`, `isotropic`, `rayleigh`, `sggx`, `tabphase`, `constvolume`, `gridvolume` |
| Textures, colours, filters, and helpers | `bitmap`, `box`, `catmullrom`, `checkerboard`, `displace`, `gaussian`, `hdrfilm`, `independent`, `irregular`, `lanczos`, `ldsampler`, `lut`, `math`, `mesh_attribute`, `mitchell`, `multijitter`, `orthogonal`, `packed`, `portal`, `rawconstant`, `regular`, `specfilm`, `srgb`, `stratified`, `tent`, `uniform`, `volume` |

## What Blender can import

COLLADA is no longer in Blender 5.3, so we do not depend on Blender for it.

| Format | Blender's own command | Settings |
|---|---|---|
| Alembic | `bpy.ops.wm.alembic_import` | 32 |
| FBX | `bpy.ops.wm.fbx_import` | 36 |
| glTF 2.0 | `bpy.ops.import_scene.gltf` | 22 |
| Motion capture, BVH | `bpy.ops.import_anim.bvh` | 13 |
| OBJ | `bpy.ops.wm.obj_import` | 36 |
| OpenUSD | `bpy.ops.wm.usd_import` | 62 |
| PLY | `bpy.ops.wm.ply_import` | 32 |
| STL | `bpy.ops.wm.stl_import` | 31 |
| SVG | `bpy.ops.import_curve.svg` | 5 |
