# Asset-only scene geometry policy

## Rules

- Do not create scene-object meshes procedurally in C++.
- Do not use primitive cubes, cones, rocks, cylinders, grass blades, or hand-built buildings/walls as substitutes for authored assets.
- Scene objects must come from approved model assets (currently GLB files under `app/src/main/assets/models/`).
- Do not add procedural first-person arms/hands or humanoid character meshes. Use an approved rigged model asset when one is supplied.
- Do not add distance fog or atmospheric haze to the world/terrain render path.
- CI checks the known forbidden procedural-geometry helpers and fog/haze code to prevent regressions.

## Current terrain exception

The current playable ground is still a generated height-field surface mesh in `landscape.cpp`. It is the terrain collision/rendering foundation, not a decorative scene-object substitute. Removing it without a replacement terrain asset would leave no traversable ground. Replace it only when an approved terrain asset and its collision representation are available.

## First-person M1911

The M1911 is rendered from the committed `m1911.glb` asset only. Its measured local long axis is X; the viewmodel transform maps local +X to the camera-forward direction. Do not construct a replacement firearm from primitive geometry.
