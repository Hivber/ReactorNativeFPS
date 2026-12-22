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
| Vegetation collision | Tree trunk colliders use CPU-scanned base anchors; shrubs/grass remain non-solid | Tree collision exists; harvesting now removes the tree collider on depletion. |
| Weapon firing | Fire control is routed to repeated tool swings while the new-game loadout has only stone tools | Firearms are not currently equipped at spawn; world weapon pickup/equipment is still pending. |
| Enemies / AI | No gameplay enemy entity or AI update path found in the inspected runtime | Not implemented. |
| Inventory / pickup | 24-slot item inventory, stable item IDs, per-item stack limits, slot move/split, harvesting, container loot, animal drops and consumable use | Implemented in source; equipment slots, manual world drop, broad item catalog registration and phone validation remain incomplete. |
| Survival | Health, hunger, thirst, food/water consumption, bandages/medkits, starvation/dehydration damage and conditional health regeneration | Basic loop implemented. Current tuning: hunger -1 per 5 minutes, thirst -1 per 3 minutes, survival damage -1 health per 30 seconds at zero hunger or thirst. Stamina, radiation, temperature and environmental effects are not implemented. |
| Crafting | One native ammo recipe: 2 iron ore + 1 coal produces 10 reserve rounds | Only this recipe is implemented; there is no general recipe registry, queue or workbench progression. |
| Building | Native foundation/wall placement, terrain and support validation, foundation sockets, Jolt colliders, damage/health and save serialization | Basic two-piece construction loop implemented; broader piece catalog, material-cost economy, doors/roofs and interaction progression remain incomplete. |
| Save / load | Player health/needs/ammo/24 inventory slots; world props, opened containers, harvest progress, animals and meat drops; player transform; separate building state | Persistent state paths and restore validation exist in source. Device restart/upgrade migration still needs phone validation. |

## Survival pacing and save migration

- Hunger now decreases by 1 point every 5 minutes of fixed-step simulation; thirst decreases by 1 point every 3 minutes.
- At zero hunger or thirst, health decreases by 1 point every 30 seconds. Health regeneration remains conditional on both needs being at least 60.
- Player-save format v2 stores the expanded tick ranges. Version-1 saves are accepted and their partially elapsed hunger, thirst and survival-damage timers are migrated proportionally, avoiding an abrupt timer reset.
- These are source changes; no new CI run or physical-device validation has been recorded for this commit.

## Basic loot interaction added

- The camera ray selects the exact world prop; the HUD distinguishes container opening, resource harvesting and the required tool.
- The player starts with a stone pickaxe and stone axe. The pickaxe is selected by default; the tool-switch control selects the axe. The M1911 is no longer the starting view model.
- Stone, iron ore and coal require the pickaxe; the three tree species require the axe. Each valid hit grants 1–2 matching resources. Resource nodes require multiple hits (rocks/ore/coal: 4–6; trees: 5–7), then grant an additional 3–6 matching resources.
- A depleted node is removed from the native world-prop list. The Filament renderer removes its entities on the next ID synchronization, and the Jolt static world is rebuilt without its collider.
- HUD displays stone, wood, iron and coal counts. This is a resource-harvesting foundation, not a finished persistent inventory, crafting, or weapon-equipment system.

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
