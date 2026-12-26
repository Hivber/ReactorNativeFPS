# ReactorNativeFPS Architecture

## Scope and safety rules

This document records the architecture found on the `main` branch during the initial audit and defines a migration path. It is deliberately an architecture baseline, not authorization for a renderer rewrite or a bulk language migration.

- Preserve the current runnable Android path while refactoring.
- Keep the game runtime native and keep JNI calls coarse-grained.
- Do not add procedural weapon, character, prop, or environment-object geometry. Existing terrain generation is legacy code and must be reviewed separately; do not expand it as a shortcut for missing art assets.
- Do not introduce a dependency until its concrete use, Android ABI support, license, binary size, and maintenance cost are checked.
- Keep ARM64 Android as the current supported target (minSdk 23).

## Current implementation correction — stable/reactor-nativefps-baseline (2026-12-26)

The active game scene is rendered by **Filament 1.75.0** through `FilamentGameView` and its own `SurfaceView`, `Engine`, `Renderer`, `Scene`, `View`, and gltfio asset/resource loaders. `MainActivity.startGameplay()` creates this view inside the same Activity/window. The old GLES renderer and `LegacyGameView` remain in the source tree, but are not the active main-scene renderer. `GameRenderer` is still used as a legacy audio/input/native bridge and for the transparent cheat overlay; that does not make GLES the main scene renderer. `FilamentPreviewActivity` remains a separate model/VRM preview path.

The native runtime currently uses Jolt Physics 5.7.0 and Recast/Detour 1.6.0. Animal navigation uses a terrain-only NavMesh; tree trunks, resource nodes, buildings, and dynamic obstacles are not baked into it.

## Historical audited implementation

The audit was performed against the repository's `main` branch, at commit `ca0e5b9b0f5497650b89b4ce803e6e631d905c96`.

| Area | Current implementation | Assessment |
|---|---|---|
| Android application | Java 17, `MainActivity`, Filament `SurfaceView`, Android manifest | Keep Java as the platform baseline; legacy GLES overlay/bridge remains. |
| Native boundary | JNI methods implemented in `reactor_native.cpp` and called from the Java GL renderer | Keep JNI; formalize a small command/state API and avoid per-frame chatty calls. |
| Main renderer | Google Filament 1.75.0 Java/JNI runtime, OpenGL ES backend, `FilamentGameView` | Active main-scene renderer on this branch; do not treat legacy GLES as the active scene renderer. |
| Native modules | `reactor_native.cpp`, `glb_models.cpp`, `landscape.cpp`, `vrm_loader.cpp` | Existing separation is partial. The game loop and gameplay state remain concentrated in `reactor_native.cpp`. |
| Model loading | `cgltf` and `stb_image` are compiled into `glb_models.cpp`; custom GLB/VRM runtime | Keep the existing glTF path; do not add Assimp as a duplicate loader without a demonstrated format requirement. |
| Filament | Filament 1.75.0 Android dependencies; `FilamentGameView` plus `FilamentPreviewActivity` | Active main-scene renderer and separate model/VRM preview. |
| VRM preview physics | Java `VRMSpringBoneRuntime` currently writes Filament node transforms | Treat as experimental. Its frame order and physics behavior need correctness work; do not treat it as a stable engine subsystem. |
| Audio | Android `SoundPool` in `MainActivity` | Keep for current short sound effects. Consider Oboe only if low-latency streaming, spatial audio, or mixer requirements justify it. |
| Android async / UI | Java | No Kotlin module was found in the audited build configuration. Kotlin is optional, not a migration requirement. |
| Build | Gradle 8.9 / Android Gradle Plugin 8.7.3 / JDK 17 / NDK 27.2.12479018 / CMake 3.22.1 | Keep the existing reproducible CI toolchain. |
| Physics dependency | No Bullet integration found in CMake | Do not add Bullet until the game requires rigid-body dynamics, joints, or robust continuous collision beyond the current custom gameplay collision. |
| Python tooling | No Python runtime dependency in the APK build path was identified from the audited project files | Use Python only in host-side asset conversion, validation, and CI tooling. |
| Rust / Vulkan | Not currently integrated | Defer until profiling or a concrete subsystem requires them. |

## Target responsibility boundaries

### Java (Android platform layer)
Own Activity and lifecycle, SurfaceView/GLSurfaceView ownership, Android permissions and document picker, touch event collection, audio focus, system services, and UI.

Java remains the default Android language because it is already integrated and stable. New Kotlin code is allowed only for a self-contained feature where coroutines or Kotlin APIs materially simplify asynchronous work. Do not create parallel Java and Kotlin implementations of the same service.

### JNI boundary
Expose coarse-grained operations: initialize/shutdown, resize, frame update, batched touch input, gameplay commands, and compact status snapshots. Keep GL and game-state ownership on the GL/native thread. Avoid one JNI call per touch coordinate, entity, bone, or rendered object.

### C++ (game runtime)
Own the frame loop, scene state, renderer, asset runtime, animation, gameplay physics/collision, AI, and gameplay rules. Split the current monolithic native entry point by responsibility while preserving behavior and JNI signatures during the transition.

Proposed native modules:
- `engine/`: lifecycle, frame timing, shared math/types.
- `render/`: OpenGL ES backend, materials, lighting, render queues, post-processing.
- `assets/`: glTF/GLB loading, texture/material upload, asset lifetime.
- `animation/`: skeletal animation and VRM runtime integration.
- `physics/`: gameplay collision and later rigid-body integration if justified.
- `gameplay/`: weapons, player, enemies, interaction, combat state.
- `world/`: scene/world data and environment streaming.

These are target boundaries, not a demand to create all directories immediately. Extract only cohesive code with tests or a clear behavior-preserving seam.

### GLSL
Move vertex and fragment shaders out of C++ raw strings into named shader assets. Add a shader validation step to CI (GLSL ES 3.00 target), and centralize shader version, material uniforms, and binding conventions. Do not change lighting or color-space behavior in the same commit as file extraction.

### Python (host-only toolchain)
Use Python for offline model inspection/conversion, texture channel validation, mesh/skin validation, asset manifests, deterministic packaging, and automated test-data generation. Python must not be required by the Android runtime.

### Optional technologies
- Filament: already owns the active main scene and remains the preview renderer; do not add a second renderer for the same game scene.
- Bullet: evaluate only for a concrete rigid-body/joint/collision need; first measure APK size, ABI support, build complexity, and Android performance.
- Oboe: evaluate if SoundPool no longer meets latency/streaming/spatial-audio requirements. Do not add OpenAL and Oboe as overlapping systems.
- Assimp: avoid duplicating cgltf for glTF. Consider only if a required import format is unsupported and conversion is not preferable.
- Vulkan: a future backend, behind a renderer interface, only after the OpenGL ES path is stable and profiled.
- Rust: defer until a separately bounded module has a clear safety or performance benefit.

## Incremental implementation order

1. **Baseline and safeguards** — preserve current APK build, add/retain CI checks, record current JNI entry points, asset formats, and thread ownership.
2. **JNI contract** — document and stabilize native lifecycle, frame, input-batch, command, and status APIs without changing gameplay.
3. **C++ responsibility split** — extract gameplay state and input handling from `reactor_native.cpp` first; then renderer/resource interfaces. Keep each extraction behavior-preserving.
4. **Shader assets** — move GLSL into files and validate compilation in CI without changing shader math.
5. **Asset pipeline** — add Python offline validators and deterministic asset metadata; keep runtime loading native.
6. **Android service boundary** — retain Java; introduce Kotlin only for a specific new async/UI subsystem if it reduces complexity.
7. **Subsystem evaluation** — benchmark and decide separately on physics/audio/Vulkan/Filament changes. No dependency is added by default.

## Acceptance criteria for each refactor

- The existing ARM64 Debug APK still builds in GitHub Actions.
- No unrelated asset, rendering, camera, control, or gameplay behavior changes.
- JNI calls are documented and thread ownership is explicit.
- Shader extraction produces visually identical output before any shader redesign.
- Asset tools run in CI without adding Python to the APK.
- New native dependencies have a recorded license, Android build method, ABI coverage, APK-size impact, and device test.
- A successful CI build is not considered a substitute for on-device validation.
