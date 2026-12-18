# Core Gameplay and Renderer Backend Work Order

Status: engineering audit and implementation order
Target branch: `fix-black-screen-circular-hud-vfx`

## Product direction

ReactorNativeFPS is an Android open-world survival game. The nuclear facility is a possible world region, not the game's overall team-FPS mode. Keep the existing native Android engine and Filament; do not migrate to Unity. Do not add unapproved model assets or generated replacement geometry.

## Current source audit (2026-12-18)

### Existing foundations observed in source

- Android Java owns the Activity, window, touch/HUD presentation, lifecycle, and Filament surface.
- `FilamentGameView` creates Filament with `Engine.Backend.OPENGL` today.
- Native C++ owns player movement state, camera state, weapon transform, basic pistol firing/reload timers, recoil/weapon sway, jump/crouch state, resource counters, world-prop records, and fixed-step simulation.
- Jolt integration exists for terrain and static-prop collision plus a character controller, with bounded fallback movement when Jolt is unavailable.
- Current interaction includes pickup of selected resource/ammunition props.
- Native source still contains a separate GLES renderer: sky shader, landscape draw, world-prop draw, and first-person weapon draw. It directly includes GLES3 headers and links GLESv3.
- Filament scene construction imports terrain and authored GLB assets, and manages scene lighting/shadows/materials.
- The current gameplay loop is not yet a complete survival-game loop. The inspected native implementation has no complete inventory/equipment persistence, crafting, building, survival needs, loot containers, quest/progression, robust enemy AI/combat, save/load world state, or multiplayer authority/synchronization.

These are source-level observations, not claims of device-tested behavior.

## Required implementation order

### Phase 1 — stabilize the existing core before changing graphics APIs

1. Establish one authoritative gameplay simulation path. Avoid having the Filament renderer and legacy GLES renderer independently own or advance gameplay state.
2. Preserve a fixed simulation timestep independent of display refresh rate. Rendering may follow 90/120/144 Hz vsync; gameplay speed must not.
3. Complete and test the player controller: walk/run, crouch, jump, camera modes, collision response, and touch input including simultaneous movement/aim/fire.
4. Complete weapon state and combat contracts: weapon data, fire modes, reload, ammunition, recoil, hit detection, damage, death, and feedback. Do not report a shot as a hit until a real hit test exists.
5. Implement a real item/inventory model with stable item IDs, stack rules, capacity, pickup/drop, equipment slots, and save/load.
6. Implement survival progression in separable systems: health, stamina, hunger/thirst only when designed, resource gathering, crafting, and world interaction.
7. Add enemy AI as a testable simulation system: perception, navigation, attack range/cooldowns, damage, death, and loot. Do not use HUD kill counters as evidence of functional AI.
8. Add persistence for player/world state and validate save migration.
9. Build repeatable gameplay tests and a representative stress scene using only approved assets.

### Phase 2 — renderer boundary preparation (start now, alongside Phase 1)

1. Keep gameplay simulation independent of Filament, OpenGL ES, and Vulkan types.
2. Define a narrow renderer-facing interface for frame submission, surface lifecycle, resource upload, and diagnostics.
3. Move remaining direct GLES drawing into Filament-managed rendering where practical. In particular, the legacy skybox/landscape/world-prop/weapon path must not silently remain an OpenGL-only dependency if Vulkan is selected for the main renderer.
4. Keep GLB/VRM parsing and gameplay asset identity separate from GPU backend handles.
5. Ensure surface loss, renderer recreation, and backend failure do not destroy authoritative gameplay state.
6. Keep fixed-step simulation and input handling independent of render callback frequency.

### Phase 3 — Vulkan-first backend (after core gameplay and representative scene stabilize)

1. Verify the exact Filament 1.75.0 Android artifact/backend support and required Android device/API constraints before implementation.
2. Attempt Vulkan initialization first where the packaged Filament build and device support it.
3. If Vulkan capability detection or initialization fails, fully tear down the failed engine/swap chain/resources and initialize the OpenGL ES backend.
4. Keep the same scene, materials, assets, lighting intent, and quality settings across both backends; do not silently lower quality on fallback.
5. Report the selected backend and the fallback reason in diagnostic logs.
6. Validate Vulkan and OpenGL ES independently on physical devices and compare correctness, frame pacing, memory, thermals, and GPU/CPU timings.
7. Do not equate API support or a successful APK build with stable 120 FPS.

## Acceptance gates

- Core gameplay: movement/combat/inventory/survival/AI/persistence pass repeatable tests without depending on render FPS.
- Renderer boundary: no gameplay system includes or calls GLES/Vulkan/Filament APIs.
- Vulkan-first: Vulkan is genuinely attempted first; OpenGL ES fallback is exercised by a forced-failure test path.
- Visual parity: both backends preserve model orientation, PBR materials, lighting, shadows, sky, and scene content.
- Performance: report measured device, refresh rate, average/1% low frame time, CPU/GPU time, memory, and thermal state. A target is not a measurement.

## Guardrails

- Do not perform a broad renderer rewrite before the gameplay simulation boundary is stable.
- Do not add Vulkan NDK linkage to the current GLES renderer and call that Vulkan support.
- Do not remove the GLES fallback.
- Do not replace user-approved assets with generated geometry or unapproved downloads.
- Do not claim completion based solely on static inspection or CI.
