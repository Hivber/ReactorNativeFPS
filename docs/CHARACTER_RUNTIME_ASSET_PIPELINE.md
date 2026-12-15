# Character Runtime Asset Pipeline

## Current project decision

- Authoring/source format: FBX is acceptable for character creation, rigging, and animation authoring.
- Runtime interchange format: GLB (glTF 2.0 binary) is the target format for the native Android renderer.
- PMX is not a primary runtime target; it belongs to the MMD ecosystem and would need a separate conversion path.
- VRM/VRMA are deliberately deferred until the GLB character path is stable. This document does not claim that a VRM/VRMA loader exists.

## Existing GLB runtime capabilities

The current native GLB loader already parses:
- glTF node parent relationships and local TRS/matrix transforms;
- mesh primitives and material texture references;
- JOINTS_0 / WEIGHTS_0 vertex attributes;
- skin joint indices and inverse bind matrices;
- animation channels for translation, rotation, and scale;
- LINEAR, STEP, and CUBICSPLINE interpolation data.

The renderer currently performs CPU skin deformation and uploads the deformed vertex buffer before drawing skinned primitives. This is a correctness-first implementation, not the intended final mobile performance path. A GPU skinning path and explicit joint-count/device limits remain future work.

## Animation correctness update

CUBICSPLINE quaternion rotation channels are now sampled with glTF Hermite interpolation and normalized before use. STEP channels now switch at the keyframe timestamp. Unsupported animation target paths and mismatched accessor component counts are ignored instead of being interpreted as TRS data.

## Required validation before shipping character assets

1. Confirm all joints referenced by JOINTS_0 are within the selected skin's joint array.
2. Confirm inverse bind matrices and node hierarchy are present and finite.
3. Verify bind pose, root motion policy, and animation clip names.
4. Test LINEAR, STEP, and CUBICSPLINE clips on Android hardware.
5. Profile CPU skinning cost with the intended character mesh complexity.
6. Verify first-person arms/weapon alignment independently from the third-person body.

## Deferred VRM / VRMA stage

When explicitly scheduled as the final format-extension stage:
- add a format-detection/adapter boundary without coupling VRM metadata into the GLB core;
- treat VRM as a glTF-derived humanoid/avatar profile, not as a replacement for the GLB parser;
- treat VRMA as animation input that must be retargeted to a compatible humanoid skeleton;
- define supported VRM versions, humanoid bone mapping, expression handling, spring/secondary motion policy, and licensing checks before implementation;
- keep the extension disabled until conformance tests and an Android sample asset are available.

No VRM or VRMA asset is added by this change.
