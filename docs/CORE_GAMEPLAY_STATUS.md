# Core Gameplay Status

This document tracks implemented behavior, not planned features.

## Current runtime facts

- The live game path is the Android `GLSurfaceView` + C++ OpenGL ES renderer in `MainActivity.GameRenderer` and `reactor_native.cpp`.
- Filament is currently a separate preview path; it is not the live world renderer.
- Jolt Physics 5.7.0 is integrated on the `integrate-jolt-filament-physics` branch. The gameplay foundation branch is layered on that branch and must not be merged into `main` directly.
- The current world uses the existing terrain and user-approved GLB assets. No new models or procedural scene-object geometry are introduced by this work.
- VRM/VRMA remains out of the active gameplay scope.

## Verified gaps from source inspection

| System | Current code evidence | Status |
|---|---|---|
| Player movement | `updateGameSimulation`, Jolt `CharacterVirtual` | Basic movement/jump path exists; device feel and collision quality are not verified. |
| Simulation timing | `nativeFrame` previously called `updateGameSimulation` once per rendered frame, bypassing the existing fixed-step accumulator | Corrected in this branch to advance at a 60 Hz fixed step using measured frame delta. |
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
- Pickup selects the nearest supported loot prop within 2.8 m and within a forward-facing cone; it removes the collected instance from the world.
- Ammo boxes add 30 reserve rounds (capped at 300); stone, iron ore and coal increment separate inventory counters.
- The Jolt static collision world is rebuilt after a pickup so the removed prop's collision box does not remain behind. The player height offset is preserved when recreating the CharacterVirtual controller.
- HUD displays the three resource counts. This is a first functional interaction, not a finished inventory/container system.

## First gameplay-foundation correction

The render loop now measures elapsed wall-clock time with `std::chrono::steady_clock` and advances gameplay through the existing 60 Hz fixed-step accumulator. The same accumulator is used by the optional JNI simulation-tick entry point. This removes the previous direct one-simulation-update-per-rendered-frame behavior, which made movement, cooldowns, reloads, regeneration and recoil decay depend on display refresh rate.

The simulation step remains capped at six updates per rendered frame and elapsed time is clamped to 100 ms to avoid an unbounded catch-up spiral after stalls.

## Validation boundary

- CI can validate Android ARM64 compilation and APK packaging.
- CI success does not validate movement feel, collision behavior, weapon hit detection, or frame pacing on a phone.
- Device testing is still required before marking the fixed-step correction as gameplay-verified.
