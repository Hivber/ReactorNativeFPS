# Open-Source Component Audit (Android Native)

> **Current-branch correction (2026-12-26):** This file's initial inventory is a historical audit snapshot. On `stable/reactor-nativefps-baseline`, Filament 1.75.0 is the active main-scene renderer, Jolt Physics 5.7.0 is the active physics runtime, and Recast/Detour 1.6.0 is used for terrain-only animal pathfinding. The older GLES/preview-only and “no navigation library” statements below are historical, not current state.

Audit target: `integrate-kloofendal-hdri` at `e2401699818d6b565c108e2a701a0ac6c3ae8787`.

This is a source-level dependency audit and integration policy. It does not authorize a renderer replacement, a complete physics engine, or unapproved game assets. No third-party runtime dependency is added by this document-only change.

## Current implementation observed

| Subsystem | Current source / dependency | Current status | Decision |
|---|---|---|---|
| Android lifecycle, touch, HUD | Java 17, `MainActivity.java`, Filament `SurfaceView`; legacy GLES overlay/bridge | Existing platform layer | Keep Java; the active scene is not rendered by `GLSurfaceView`. |
| Game renderer | Filament 1.75.0 via `FilamentGameView`; C++17 supplies simulation/world data | Active main-scene renderer | Keep Filament as the main renderer; legacy GLES is not the active scene path. |
| Model parsing | `cgltf.h` compiled in `glb_models.cpp` | Existing GLB/glTF loader | Keep; do not add Assimp as a duplicate glTF loader. |
| Image decoding | `stb_image.h` compiled in `glb_models.cpp` / landscape code | Existing texture and HDR decode path | Keep; audit version and license notice before upgrades. |
| VRM parsing | Vendored VRMC VRM header + nlohmann JSON; `vrm_loader.cpp` | Existing native VRM parse path | Keep and test against VRM 0.x / 1.0 fixtures before replacing. |
| VRM preview / animation | Java `VRMAPlaybackRuntime.java`, `VRMSpringBoneRuntime.java`; Filament preview activity | Experimental preview-side runtime | Keep isolated; validate transform order, animation timing and Spring Bone behavior before moving it into gameplay. |
| Preview rendering | `FilamentPreviewActivity`, Filament 1.75.0 | Separate model/VRM preview in addition to the active Filament main scene | Keep the preview isolated from the main scene lifecycle. |
| Physics / collision | Jolt Physics 5.7.0, `physics_world.cpp` | Active CharacterVirtual, terrain heightfield and static/building collision | Keep Jolt; preserve `JPH::Ref<CharacterVirtual>` ownership and lock ordering. |
| Audio | Android `SoundPool` in `MainActivity.java` | Short sound effects | Keep for current gunshot/UI effects. Evaluate Oboe only if streamed audio, mixer, spatial audio or measured latency needs arise. |
| Navigation | Recast/Detour 1.6.0, `animal_navigation.cpp` | Active terrain-only animal NavMesh and cached path following; no tree/building/resource obstacle baking | Keep; add obstacle representation and navigation tests before claiming full world avoidance. |
| Build | Gradle, Android Gradle Plugin, NDK, CMake; CI builds ARM64 APK | Existing build pipeline | Keep; dependencies must build for Android ABIs actually shipped and be pinned. |

## Candidate libraries and disposition

### Collision queries (not a physics engine)

**First candidate: libccd** — https://github.com/danfis/libccd

- BSD-3-Clause; small, focused C library.
- Provides GJK/EPA and MPR queries for pairs of convex shapes.
- Does not provide a world manager, broadphase scene index, terrain system, character controller, gravity, rigid bodies or joints.
- Potential role: narrow-phase overlap / distance queries behind a small project-owned adapter.
- Limitation: concave triangle meshes need decomposition or another query path; do not assume it directly solves terrain and arbitrary GLB mesh collision.
- Gate: vendor a pinned commit, preserve license text, compile for Android ARM64, add deterministic shape-pair tests, and benchmark before replacing any current collision behavior.

**Second candidate: FCL** — https://github.com/flexible-collision-library/fcl

- More complete geometric collision / distance / continuous-collision query API, including triangle meshes.
- Has a larger dependency surface (commonly Eigen and libccd) and more integration/build weight.
- Keep as a research alternative, not the first Android integration choice. Verify the exact upstream license and transitive dependency licenses at the pinned revision before use.

No Bullet, PhysX, Jolt, Box2D 3D, or other complete rigid-body physics engine is approved for this project.

### Navigation

**Recast Navigation / Detour** — https://github.com/recastnavigation/recastnavigation

- Candidate for offline/runtime navmesh generation and path queries.
- It is a navigation library, not a physics engine.
- Evaluate only when AI pathfinding is an active requirement; keep navmesh generation out of the per-frame hot path where possible.
- Confirm zlib license notices and Android build integration at the chosen revision.

### Audio

**Current: Android SoundPool.** Keep it for short, preloaded sound effects.

**Conditional candidate: Oboe** — https://github.com/google/oboe

- Consider only for streamed music, low-latency continuous audio, mixing or spatial audio requirements.
- It is not justified merely to play a few short effects. Avoid running overlapping audio backends.

### Asset and animation pipeline

- Keep `cgltf` as the native glTF/GLB parser already in the project.
- Keep `stb_image` for image/HDR decoding unless a measured format or memory issue requires a replacement.
- Keep the current VRM parser and preview animation code isolated while correctness tests are developed.
- Do not add Assimp solely to parse GLB; that duplicates existing capability.
- Do not add an unrelated VRM runtime until it is proven to support the exact VRM/VRMA versions, expression semantics, humanoid mapping and Spring Bone behavior required here.

### Rendering and lighting

- The live game renderer is OpenGL ES; Filament is currently used by the preview path.
- Filament is a possible future renderer reference, but merging it into the live scene would be a renderer project, not a small dependency addition. No renderer switch is proposed by this audit.
- HDRI sampling is not equivalent to shadow mapping. Real-time shadows remain a separate renderer feature and must be implemented/tested without regressing the current GLES path.

## Integration rules

1. Prefer focused libraries over full engines.
2. Check upstream activity, exact pinned revision, license and every transitive license before adding code.
3. Verify Android NDK / ARM64 compilation in CI; never rely on desktop-only success.
4. Add one subsystem at a time behind a narrow adapter. Preserve existing behavior until parity tests pass.
5. Measure APK size, startup time, frame time, native memory and low-end-device behavior.
6. Do not download or add game models, textures, sounds or maps unless the user supplied or explicitly approved them.
7. Keep CI for source validation, Android build and packaging checks; do not make CI fetch unapproved runtime assets.

## Recommended implementation order

1. Finish source inventory and behavior tests for the existing player/prop collision path.
2. Prototype libccd in an isolated native test target (not the game loop); verify ARM64 build and convex-shape cases.
3. Design the game's collider data model (capsule for player, boxes/capsules/convex hulls for props; terrain handled separately) and broadphase strategy. This adapter/world index is project integration code, not a replacement physics engine.
4. Integrate only if tests show a clear improvement over current behavior. Keep a rollback path.
5. Evaluate Recast/Detour when AI navigation is ready.
6. Keep SoundPool, cgltf, stb_image and current VRM parser unless profiling or compatibility tests establish a concrete reason to replace them.

## Known documentation drift

The repository README and the older architecture document contain statements that no longer fully match the current branch (for example, current committed model-pack assets, HDRI, and the Filament preview dependencies). Update those documents separately after this audit is reviewed; do not use the outdated README as the authoritative asset inventory.
