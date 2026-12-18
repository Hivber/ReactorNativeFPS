# Core Gameplay Status

This document tracks implemented behavior, not planned features.

## Current runtime facts

- The live game path is `MainActivity` + `FilamentGameView`, which owns the primary Android surface and renders the world with Filament.
- `FilamentGameView.renderFrame()` calls `nativeSimulationTick(deltaSeconds)` before reading camera state; the legacy `nativeFrame()` JNI renderer is not the active primary render path.
- Jolt Physics 5.7.0 is integrated on the `integrate-jolt-filament-physics` branch. The gameplay foundation branch is layered on that branch and must not be merged into `main` directly.
- The current world uses the existing terrain and user-approved GLB assets. No new models or procedural scene-object geometry are introduced by this work.
- VRM/VRMA remains out of the active gameplay scope.

## Verified gaps from source inspection

| System | Current code evidence | Status |
|---|---|---|
| World prop rendering | `FilamentGameView.loadGameScene` created prop instances but did not queue their assets or entity sets for asynchronous upload / scene attachment | Fixed in this branch: approved prop instances now enter the resource upload queue and scene entity queue. |
| Player movement | `updateGameSimulation`, Jolt `CharacterVirtual` | Basic movement/jump path exists; device feel and collision quality are not verified. |
| Simulation timing | Active `FilamentGameView` already passed measured frame delta to `nativeSimulationTick`, which used the 60 Hz fixed-step accumulator. The legacy `nativeFrame` path called simulation once per frame. | Active path already fixed-step; this branch aligns the unused legacy fallback. No active-path timing improvement is claimed. |
| Terrain collision | Jolt heightfield built from the existing terrain height sampler | Implemented in code; device validation pending. |
| Solid prop collision | Static oriented boxes derived from approved GLB bounds | Approximate bounds only; not per-triangle collision. |
| Vegetation collision | Trees/shrubs/grass excluded from static boxes | Not implemented; tree-trunk-only collision remains a requirement. |
| Weapon firing | Ammo, cooldown, reload, recoil and shot event counters exist | Basic firing feedback exists; projectile/raycast hit resolution and damage are not implemented in the inspected path. |
| Enemies / AI | No gameplay enemy entity or AI update path found in the inspected runtime | Not implemented. |
| Inventory / pickup | World props are rendered as instances; no item ownership, pickup or inventory state found in the inspected runtime | Not implemented. |
| Survival / crafting / building | No runtime systems found in the inspected path | Not implemented. |
| Save / load | A persistent world seed is stored in Android preferences | Only seed persistence; player/world gameplay state persistence is not implemented. |

## Basic loot interaction added

- Added a dedicated pickup control.
- Pickup selects the nearest supported loot prop within 2.8 m and within a forward-facing cone; stable prop IDs let the Filament renderer remove the corresponding scene entities after collection.
- Fixed a world-loading omission: approved GLB prop instances are now added to the asynchronous resource-loading queue and their entity arrays are attached to the scene when resources finish uploading.
- Ammo boxes add 30 reserve rounds (capped at 300); stone, iron ore and coal increment separate inventory counters.
- The Jolt static collision world is rebuilt after a pickup so the removed prop's collision box does not remain behind. The player height offset is preserved when recreating the CharacterVirtual controller.
- HUD displays the three resource counts. This is a first functional interaction, not a finished inventory/container system.

## First gameplay-foundation correction

The legacy `nativeFrame()` path now measures elapsed wall-clock time with `std::chrono::steady_clock` and advances gameplay through the same 60 Hz fixed-step accumulator used by `nativeSimulationTick()`. The active Filament renderer already called `nativeSimulationTick(deltaSeconds)` before this branch, so this change only aligns the fallback path; it does not newly fix refresh-rate dependence in the active renderer.

The simulation step remains capped at six updates per rendered frame and elapsed time is clamped to 100 ms to avoid an unbounded catch-up spiral after stalls.

## Startup rendering and touch HUD correction

- The loading overlay now waits for both resource completion and a successful Filament `beginFrame` / `render` / `endFrame` cycle before dismissing. A scene initialization or frame exception stays visible as an error instead of being hidden after a fixed timeout.
- The active render loop uses Choreographer vsync callbacks directly; FramePacer rejection heuristics no longer gate frames, avoiding a possible first-frame starvation path on devices where the pacing status repeatedly rejects presentation.
- All action buttons are translucent circles again; the movement joystick remains circular and the backpack/panel layout remains rectangular.
- This is a source-level correction. Device-specific black-screen reproduction and visual quality still require phone testing.

## Validation boundary

- CI can validate Android ARM64 compilation and APK packaging.
- CI success does not validate movement feel, collision behavior, weapon hit detection, or frame pacing on a phone.
- Device testing is still required before marking prop visibility, pickup behavior, collision rebuilding and frame pacing as gameplay-verified.

## UI visual direction

- The HUD and backpack overlay use a consistent Rust-inspired survival-game visual language: dark translucent rectangular panels, square corners, thin desaturated green-gray borders, muted text and restrained amber highlights.
- Action buttons are translucent circular controls with simple white line icons; the movement joystick remains circular because it is an analog input surface.
- Loading overlay dismissal is gated on both resource completion and a successfully presented first Filament frame. Render initialization/frame exceptions remain visible instead of being hidden as a completed load.
- Choreographer already supplies display-vsync callbacks; FramePacer heuristics no longer gate rendering because repeated frame rejection could leave the primary SurfaceView black on some devices.
- The backpack overlay includes a 6-column item grid, equipment-slot layout and bottom quickbar. Current resource/ammunition counts are displayed; equipment slots and quickbar are visual placeholders and are not yet connected to item drag/drop or equipment logic.
- Loading progress and the model-preview entry use the same square, subdued treatment.
