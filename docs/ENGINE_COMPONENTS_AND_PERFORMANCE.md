# Engine Components and Performance Architecture

This document distinguishes code maintained in this repository from external engines, libraries, Android platform APIs, and bundled single-header dependencies. It describes the current source/build configuration.

## Written and maintained in ReactorNativeFPS

| Component | Source location | Responsibility |
|---|---|---|
| Game rules and player simulation | `app/src/main/cpp/reactor_native.cpp` | Player movement state, weapons, recoil, survival values, inventory, pickups, animal AI, combat events, world state and JNI gameplay endpoints |
| Terrain and environment logic | `landscape.cpp/.h` | Terrain mesh/texture handling, height queries and environment data integration |
| Building gameplay | `building_system.cpp/.h`, `building_world.cpp/.h` | Placement rules, building state, spatial queries, support/network logic and persistence |
| GLB runtime integration | `glb_models.cpp/.h`, `glb_geometry_scan.cpp/.h` | Model registration, geometry inspection and project-side model/material integration |
| VRM integration layer | `vrm_loader.cpp/.h` | Project-side VRM parsing/validation and model data integration |
| Cheat/debug features | `cheat_console.cpp/.h` | In-game debug console and debug spawn interface |
| Physics integration | `physics_world.cpp/.h` | Project-owned Jolt world setup, character movement, terrain/building colliders and synchronization |
| Android application and UI | `MainActivity.java`, `GameSettingsView.java`, HUD and overlay Java sources | Activity lifecycle, touch input, settings, menus, audio bridge, UI and JNI calls |
| Filament scene/render integration | `FilamentGameView.java` | Engine/view lifecycle, scene entities, camera, materials, resource loading, culling, animation updates and frame scheduling |
| Performance instrumentation | `PerformanceMonitor.java` and native timing counters | VSync/submitted-frame statistics, CPU phase timings, memory sampling, Jolt lock/movement timing and asynchronous GPU timing |

These are project source files. Some use external APIs or libraries; that does not make the gameplay systems or integration code external components.

## External engines, libraries and platform components

| Dependency | How it enters the project | What it provides |
|---|---|---|
| Google Filament 1.75.0 | Gradle: `filament-android`, `gltfio-android`, `filament-utils-android`; Filament material tools | PBR renderer, scene graph, camera, materials, glTF runtime, lighting, shadows, post-processing and GPU frame information |
| Jolt Physics 5.7.0 | CMake FetchContent, pinned to commit `cf16769bb0ede9c45d57d06068ff0689e9702f5c` | Collision detection, broad phase, shapes, character controller and physics job system |
| Android SDK / Android framework | Android platform APIs | Activity/window/display, Choreographer, Handler threads, touch events, SoundPool, storage and lifecycle |
| Android NDK, JNI, GLES 3 | Native toolchain and system libraries | C++/Java boundary, native shared library, OpenGL ES 3 calls and Android logging |
| cgltf | Bundled header `app/src/main/cpp/cgltf.h` | glTF/GLB parsing primitives used by project-side model code |
| stb_image | Bundled header `app/src/main/cpp/stb_image.h` | Image decoding primitives used by native asset handling |
| nlohmann/json | Bundled header `third_party/vrm/nlohmann/json.hpp` | JSON parsing used by VRM handling |
| VRMC VRM schema header | Bundled header `third_party/vrm/VRMC/VRM.h` | VRM data/schema definitions used by the project VRM integration |
| CMake / Gradle / Android Gradle Plugin | Build configuration | Build orchestration, dependency resolution and native compilation |

## Important distinctions

- **Filament is an external rendering engine.** `FilamentGameView.java` and the project scene/gameplay code around it are ReactorNativeFPS code.
- **Jolt is an external physics engine.** `physics_world.cpp` is the project's own adapter and game-specific physics integration; it does not replace Jolt's solver.
- **GLB, VRM and image decoders are file-format/runtime dependencies.** The project-side asset registration, scene setup, gameplay use and rendering integration are maintained here.
- **Models, textures, HDRI files, sounds and effects are content assets, not engine components.** Their authorship/licensing must be assessed per asset and its accompanying credit/license file.

## Performance architecture changes in this revision

1. Keep fixed-step native simulation running on each display callback, independent of whether Filament accepts a render frame.
2. Ask Filament `beginFrame()` before expensive scene/JNI synchronization. A rejected frame skips scene synchronization and GPU submission instead of doing work that cannot be displayed.
3. Advance render-driven animation and transient visual effects by elapsed time since the previous accepted render frame, so a 60 FPS cap on a 120 Hz display does not halve animation speed.
4. Reuse Java float buffers for high-frequency animal, animal-drop and debug-drop snapshots. JNI writes directly into those arrays; buffers grow only when the population exceeds capacity.
5. Measure world synchronization separately from visibility culling and divide render-only phases by accepted frames, while callback/simulation phases remain callback averages.
6. Measure Jolt character-path lock acquisition wait separately from total character movement/update time. These counters are sampled by the background performance monitor.
7. Keep Filament asynchronous GPU timing sampling and the GPU-behind indicator; GPU queries remain non-blocking and are not performed synchronously per frame.
8. Derive Filament display pacing from the actual current Android display refresh rate both at engine initialization and when graphics settings are applied.

## Validation requirements

A successful CI build proves source compilation and packaging, not device performance. Real-device validation must compare identical scenes and camera paths at 60/90/120 FPS and record at least 30 seconds per run, then repeat after thermal stabilization. Compare submitted-frame P50/P95/P99, hitch count, render misses, callback CPU, simulation CPU, world sync, visibility culling, render submit, Jolt lock wait/move time, GPU duration and GPU-behind events. Keep render resolution at 100% and do not infer a GPU bottleneck from CPU submit time alone.

 
## First external-component phase

| Dependency | Version | Integration status |
|---|---|---|
| meshoptimizer | v1.3, MIT | Used in the custom GLB preview path to reorder triangle indices for vertex-cache locality. Vertex IDs remain unchanged, preserving skinning and morph-target source arrays. |
| Recast Navigation | v1.6.0, zlib-style license | Recast, Detour and DetourCrowd are built and linked as the navigation foundation. Existing animal AI is not switched to NavMesh until authored world collision geometry can feed a tested navmesh build pipeline. |
| Google Benchmark | v1.10.0, Apache-2.0 | CI-only host benchmark for the mesh optimization path; it is not packaged into the Android APK. |

### KTX2 decision

KTX2 is deliberately not enabled in this integration. The project has two asset paths: Filament's glTF runtime and a custom GLES GLB preview renderer that decodes embedded images through stb_image. Enabling KTX2 before both paths have a defined and tested Basis/KTX2 transcode route risks missing textures or broken materials. KTX2 remains a follow-up: establish one supported KTX2/BasisU encoding profile, add runtime transcode support to the custom GLB path, and verify GPU format fallback before converting shipped textures. Existing PNG/HDR assets remain unchanged.

### Scope and safety

- meshoptimizer changes triangle index ordering only; it does not rewrite source GLB assets or reorder vertices.
- Recast/Detour are compiled as reusable libraries, but animal movement remains unchanged until world-geometry extraction, navmesh baking and path following are validated together.
- Google Benchmark results are diagnostic baselines, not device FPS claims or hard performance promises.
- This phase does not change render resolution, graphics settings, materials or game assets.


### Build integration correction

The initial Filament animal-instance preallocation now reads the native animal snapshot through the reusable `filamentAnimalStatesInto` JNI buffer API. This removes the stale allocation-returning Java method call and keeps startup preallocation aligned with the per-frame snapshot path.
