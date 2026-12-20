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
| Weapon firing | The tool switch cycles pickaxe, axe and the existing M1911; firing consumes ammunition and performs approximate animal/world ray tests. | Basic firearm path exists; general enemy damage, weapon pickup/equipment and device feel remain incomplete or unverified. |
| Animals / AI | Seeded chicken, pigeon, coyote and polar-bear entities have wander, flee, predator pursuit, attack, damage, death and drop paths in `reactor_native.cpp`; living animal state and meat drops are locally saved/restored with stable seed-derived IDs. | Basic behavior/persistence implemented; obstacle avoidance, animal physics, long-term behavior and device behavior remain unverified. |
| Inventory / pickup | Native inventory has stable item IDs, 24 stack slots, a 99-item stack limit, add/remove/count, split and move operations. Harvesting, animal food drops, containers, food/water consumption and the existing HUD now use the same inventory state; the grid renders actual native slots and supports moving, swapping, merging and long-drag half-stack splitting. The six-slot quickbar binds item IDs to live inventory counts and consumes food/water. | Partial; equipment binding, true storage-container synchronization and multiplayer persistence are not implemented. Ammo remains weapon state. Phone validation pending. |
| Survival | Hunger/thirst drain, food/water use, starvation/dehydration damage and conditional health regeneration run in the native fixed-step simulation. A death overlay and respawn-to-start-area action are now wired through the simulation thread and Jolt character teleport. Respawn restores health to 100 and hunger/thirst to 75; inventory and ammunition are retained because death drops are not implemented. | Basic loop implemented and player survival stats are locally persisted; respawn/device interaction still need phone validation. |
| Crafting / building | The native fixed-step simulation now accepts atomic crafting requests for cooked meat, purified water and ammo bundles from live inventory; the existing backpack UI exposes each recipe and reports success/failure. | Crafting is implemented for three survival recipes with material checks and capacity/ammunition limits. Building, durability and structure persistence remain not implemented. |
| Save / load | Android private preferences store and restore player position/view, health, hunger/thirst, ammunition, selected tool, all 24 inventory slots, resource-node depletion/hit progress, container opened state, living animal state and meat drops; saves occur every 15 seconds and when the Activity pauses. | Partial local save only; buildables, actual container storage (containers currently grant fixed loot), and server-side persistence are not implemented. Restore validates schema, world-prop/animal IDs, player bounds and item stacks. |

## Basic loot interaction added

- The camera ray selects the exact world prop; the HUD distinguishes container opening, resource harvesting and the required tool.
- The player starts with a stone pickaxe and stone axe. The pickaxe is selected by default; the tool-switch control selects the axe. The M1911 is no longer the starting view model.
- Stone, iron ore and coal require the pickaxe; the three tree species require the axe. Each valid hit grants 1–2 matching resources. Resource nodes require multiple hits (rocks/ore/coal: 4–6; trees: 5–7), then grant an additional 3–6 matching resources.
- Resource, food and water quantities now share a fixed-capacity native inventory (24 slots, 99 per stack). Harvesting refuses a hit if its full reward would not fit; animal drops remain in the world when the inventory cannot accept them; containers stay closed if their inventory rewards do not fit. The existing backpack layout is preserved and renders actual stack slots, including wood and occupied-slot count. A toast reports failed pickups.
- Inventory stack split and move/merge behavior is implemented and covered by a host-side unit test. The existing backpack supports drag-to-move/swap/merge and long-drag-to-split-half; requests are applied on the native simulation thread.
- The game periodically saves player location/view, survival stats, ammunition, selected tool, exact inventory slots, remaining world-prop IDs with harvest/open state, living animal AI/health state and meat drops to Android private preferences. On load it reconciles saved IDs with the deterministic seeded world, removes previously depleted nodes, restores hit progress/opened containers, rebuilds Jolt static collisions and removes animals already killed. Buildings and actual container storage are not saved.
- A depleted node is removed from the native world-prop list. The Filament renderer removes its entities on the next ID synchronization, and the Jolt static world is rebuilt without its collider.
- HUD displays stone, wood, iron and coal counts. This is a resource-harvesting foundation, not a finished container-aware, multiplayer inventory, crafting, or weapon-equipment system.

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
- The backpack overlay includes a 6-column item grid, equipment-slot layout and bottom quickbar. Resource, food and water counts come from the native item stacks; ammunition remains weapon state. Grid slots support drag-to-move/swap/merge and long-drag-to-split-half, and dragging an item onto a quickbar slot binds it for live count display and food/water use. Equipment slots remain visual placeholders; true storage-container synchronization is not implemented.
- Player death now exposes an explicit “在初始营地复活” action. The button enqueues a native request; the fixed-step simulation restores the player and teleports the Jolt character to the existing start position. Until death drops exist, the current inventory/ammunition are retained. This path is source/build verified only; touch behavior and collision placement still require device testing.
- Local player/inventory, resource-node/container-open and animal/drop state are written every 15 seconds and on Activity pause, then restored after world initialization. Building persistence remains outstanding, and save/restore has not been validated on-device.
- Loading progress and the model-preview entry use the same square, subdued treatment.
