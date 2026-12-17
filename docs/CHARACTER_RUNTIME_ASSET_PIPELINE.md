# Character Runtime Asset Pipeline

## Active runtime decision

- Character runtime format: GLB (glTF 2.0 binary).
- The existing native C++ GLB loader is the game-side model path. It parses node hierarchy, mesh primitives, PBR materials, skin joints, inverse bind matrices, and glTF animation channels.
- The isolated Filament preview accepts GLB files only. Imported files must use the `.glb` extension and pass GLB v2 header/length validation.
- VRM and VRMA application entry points are disabled. They are not part of the active character loading or animation path.

## Deferred source retained

The following source is intentionally retained for possible future reactivation, but must not be connected to the active runtime without an explicit project decision and validation:
- `VRMAPlaybackRuntime.java`
- `VRMSpringBoneRuntime.java`
- `vrm_loader.cpp` / `vrm_loader.h`
- `third_party/vrm/`

The GLB-only preview does not instantiate VRM/VRMA runtimes or Spring Bone simulation. No VRM/VRMA import button, animation control, or physics control is exposed.

## Existing GLB runtime capabilities

The native GLB loader parses:
- glTF node parent relationships and local TRS/matrix transforms;
- mesh primitives and material texture references;
- JOINTS_0 / WEIGHTS_0 vertex attributes;
- skin joint indices and inverse bind matrices;
- animation channels for translation, rotation, and scale;
- LINEAR, STEP, and CUBICSPLINE interpolation data.

The renderer currently performs CPU skin deformation and uploads the deformed vertex buffer before drawing skinned primitives. This is a correctness-first implementation, not the intended final mobile performance path. A GPU skinning path and explicit joint-count/device limits remain future work.

## Character asset status

No dedicated humanoid GLB character asset is currently committed under `app/src/main/assets/models/`. The existing M1911, barrel, ammunition box, and chest assets are not character substitutes. A user-provided, licensed humanoid GLB must be added before a character can be instantiated in the game world.

## Required validation before shipping character assets

1. Confirm all joints referenced by JOINTS_0 are within the selected skin's joint array.
2. Confirm inverse bind matrices and node hierarchy are present and finite.
3. Verify bind pose, root motion policy, and animation clip names.
4. Test LINEAR, STEP, and CUBICSPLINE clips on Android hardware.
5. Profile CPU skinning cost with the intended character mesh complexity.
6. Verify first-person arms/weapon alignment independently from the third-person body.
7. Confirm the model is a standard GLB and does not depend on VRM/VRMA-only runtime extensions.

## Future VRM / VRMA work

VRM/VRMA can only be re-enabled as a separate, explicitly approved extension after the GLB character path is stable, with validated humanoid mapping, animation retargeting, Spring Bone ordering, and Android hardware tests. Until then, the retained source remains dormant.
