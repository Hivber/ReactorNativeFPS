# Asset-only scene geometry policy

## Rules

- Do not create scene-object meshes procedurally in C++.
- Do not create terrain meshes or terrain textures procedurally.
- Do not use primitive cubes, cones, rocks, cylinders, grass blades, or hand-built buildings/walls as substitutes for authored assets.
- Scene objects must come from user-supplied or explicitly approved model assets.
- Do not add procedural first-person arms/hands or humanoid character meshes. Use an approved rigged model asset when one is supplied.
- Do not add distance fog or atmospheric haze to the world/terrain render path.

## Known unresolved violation: terrain

The active Filament game path still obtains a generated height-field mesh and generated base/normal/ORM texture data from `landscape.cpp`:

- `terrain(x, z)` computes terrain height from noise and trigonometric functions.
- `landscapeBuildMesh()` creates a 129 × 129 terrain mesh.
- `buildTerrainTextureData()` synthesizes base-color, normal, and ORM texture pixels.
- `nativePrepareFilament()` builds those buffers; Java copies them through JNI and wraps them into a runtime GLB for Filament.

This is procedural terrain geometry and procedural texture generation. It conflicts with the stricter asset-only requirement and is **not considered compliant**. The earlier terrain exception is withdrawn.

Do not expand or decorate this generated terrain. Replacing it safely requires a user-supplied or explicitly approved authored terrain asset together with a matching collision representation. Until that asset exists, this remains an open blocker.

The CI guard checks scene-object primitive helpers and fog/haze regressions. It also emits a warning while the known terrain generator remains; a passing build does not mean the terrain requirement has been satisfied.

## First-person M1911

The M1911 is rendered from the committed `m1911.glb` asset only. Its measured local long axis is X; the viewmodel transform maps local +X to the camera-forward direction. Do not construct a replacement firearm from primitive geometry.
