# ReactorNativeFPS UI Redesign Specification

Status: Phase 1 implementation baseline; full UI replacement remains in progress  
Updated: 2026-12-31

## 1. Product constraints

- Mobile-first Android survival FPS; landscape orientation and simultaneous multi-touch are first-class requirements.
- Hard-edged rectangular geometry with a natural open-world survival visual language; avoid military-industrial, tactical-command and camouflage styling. No rounded cards, rounded buttons or pill-shaped panels.
- Health, hunger and thirst HUD indicators are drawn directly over the world. No gray backing panels, gray cards or gray bar tracks.
- No fog. UI and scene composition must not use haze/fog to hide missing world geometry or loading boundaries.
- Keep 100% render resolution. Performance work targets frame-time spikes, CPU/GPU cost, synchronization, allocations, resource decode/upload and lock contention rather than lowering render scale.
- UI communicates state and affordances immediately. No fake success/failure notifications for ordinary building placement; preview colors and contextual visuals carry placement validity.

## 2. Research references and extracted patterns

| Reference | Useful pattern | Application |
|---|---|---|
| The Long Dark HUD analysis, Game Developer | Survival states grouped semantically; critical needs remain quickly discoverable; contextual notices reduce persistent clutter; color encodes severity. | Persistent vitals with no backing plate; contextual status and pickup feedback; danger colors reserved for urgent states. |
| Call of Duty: Mobile controls, Activision | Movement and camera look use separate screen regions; combat and utility controls are positioned for touch reach; battle royale adds compass, loadout, teammate and revive affordances. | Preserve independent movement/look/fire/aim touch channels; edge-position action controls; top compass and clear weapon/ammo region. |
| Rust official UI refresh / Facepunch | Inventory, crafting and item information share consistent interaction patterns; settings categories and search improve navigation; item details can expose 3D previews and breakdown actions. | Shared item-detail model across inventory, crafting and containers; consistent headers, slot grids, actions and settings categories. |
| Unity game UI/UX guidance | Prioritize outputs by importance and update frequency; use familiar affordances; provide immediate feedback; remove unnecessary elements. | Critical combat/vitals first; infrequent management controls in overlays; every touch action has visible response. |
| Game Developer, Death and Consequence in Game Design | Death consequence must fit the game and preserve player agency; avoid arbitrary frustration. | A visible, actionable respawn route; future spawn-point and consequence decisions must be explicit product rules. |
| GDC, The Gamer's Brain (affordances) | A visible action must communicate what input activates it; unclear prompts violate player expectations. | Death screen must show a clearly framed respawn action with a matching touch target. |
| Game Developer, Designing Player Death | Consequences should fit the world and allow players to understand and recover from failure. | Death UI explains the recovery action and its consequence without shaming the player. |

Source URLs:
- https://www.gamedeveloper.com/design/long-dark-survival-game-hud-ui
- https://blog.activision.com/call-of-duty/2019-10/Getting-a-Grip-on-the-Call-of-Duty-Mobile-Controls
- https://rust.facepunch.com/news/harder-core
- https://unity.com/blog/video-game-ui-ux-basics
- https://www.gamedeveloper.com/design/death-and-consequence-in-game-design
- https://media.gdcvault.com/gdc2016/Presentations/Hodent_Celia_TheGamersBrain.pdf
- https://www.gamedeveloper.com/design/designing-player-death-using-intention-and-meaning-to-add-depth

These are representative references relevant to this project's feature set, not a claim that every game UI on the internet has been exhaustively reviewed. Do not copy proprietary art, icons, text or pixel layouts.

## 3. Global visual system

- Geometry: square corners, straight edges, aligned rectangular grids, consistent 1 px / 2 px border hierarchy.
- Palette: warm charcoal overlays; weathered stone and wood neutrals; forest/moss greens; restrained clay/amber action accents; terracotta danger states; river/water blue. Avoid camouflage patterns, military olive drab, steel-blue command panels and gray plates behind vitals.
- Typography: readable contemporary sans-serif for descriptions and settings, with restrained condensed display type only for short headings/numeric combat data; fixed hierarchy for title, section, body and metadata.
- Layout: normalized anchors plus safe-area insets; do not rely on a single hard-coded device resolution. Maintain readable hit targets on narrow and wide landscape screens.
- Motion: short, functional transitions only; no long blocking transitions. Do not animate persistent HUD elements unnecessarily.
- Feedback: contextual world action prompts, pickup icon + quantity, damage direction/health change, reload state and invalid placement preview. Avoid generic toast spam.

## 4. Screen and component requirements

### Gameplay HUD
- Top: centered camera-driven compass; only real map data may create a minimap.
- Survival vitals: health, hunger and thirst as text/icon + colored fill, directly over the world with no gray panel or gray track.
- Left: movement joystick and independent fire control.
- Right: aim, jump, crouch, interaction, reload and other combat actions; controls support pointer-ID multi-touch without stealing movement/look input.
- Bottom: weapon slots, selected state, ammunition and fire mode.
- Context: interaction prompt appears only for a valid targeted object; placement preview remains blue/red without success/failure toast.

### Inventory and containers
- One consistent grid and item-slot implementation.
- Equipment, player inventory, selected-item details and container loot use stable columns/regions.
- Selected-item detail includes name, icon, quantity, description and available actions; avoid duplicating item logic in separate screens.
- Drag/drop supports swap, stack merge, split and drop-to-world. Hover/target slot receives a high-contrast outline.
- Keep the game hotbar visible or clearly represented while inventory is open.

### Crafting
- Recipe list and detail use the same item-detail component as inventory.
- Show required inputs, output, quantity and disabled state with explicit reason.
- Craft action must immediately show a result in the inventory/pickup feedback.

### Settings
- Categorized sections for graphics, audio, controls, gameplay and accessibility.
- Search/filter for settings as the number of controls grows.
- Controls use explicit labels, current values and reset behavior; sliders and toggles must be touch-sized.
- Display resolution/render scale remains fixed at 100% unless the user changes that requirement.

### Pause and loading
- Pause screen is a hard-edged overlay with resume, settings and save/exit actions only where implemented.
- Loading screen shows real stage progress; shader warm-up text remains 正在预热着色器.
- Do not synthesize progress or hide a failed load behind a completed bar.

### Death and respawn
- Death screen clearly identifies the state and provides an explicit rectangular respawn action.
- The action must be connected to the native simulation state transition, not merely a visual button.
- Current Phase 1 policy: respawn at the original world entry point; retain inventory and current hunger/thirst meters. This is a conservative non-destructive default, not a final multiplayer/bed/spawn-point design.
- The screen must not claim a lost-item penalty or recovery mechanic unless the simulation actually implements it.

## 5. UI architecture replacement plan

The current MainActivity.HudView is a monolithic Canvas implementation. Replace it incrementally with a small shared UI layer rather than continuing to add unrelated draw code:

1. GameUiTheme: palette, typography, spacing, borders and responsive scale. Implemented as a shared primitive; its palette is corrected to natural open-world survival rather than military-industrial.
2. GameUiLayout: safe-area and normalized layout calculations.
3. HudOverlayView: gameplay-only HUD and multi-touch controls.
4. InventoryScreenView: reusable inventory/container/crafting grid and item detail. First rendering extraction is now in InventoryScreenRenderer; touch/state ownership remains to be migrated.
5. MenuScreenView: settings, pause and loading panels.
6. DeathScreenView: extracted standalone death/recovery overlay with its own input handling, shared theme tokens, state-driven visibility and native respawn callback.
7. GameUiState: immutable snapshots from native state; UI mutates native gameplay state only through explicit commands.

Keep the current Java + C++17 + JNI + Filament architecture. Do not introduce a new rendering engine or a large UI framework solely for this redesign. Use reusable Android view/canvas primitives and keep rendering allocations bounded.

## 6. Performance and acceptance criteria

- Preserve the 100% render scale.
- Record frame interval, callback CPU time, simulation, world sync, player/animal/building sync, tree culling, render submission and GPU timing.
- Track p50/p95/p99 frame time and spikes, not only average FPS.
- Investigate per-frame allocations, repeated string formatting, full HUD redraws, resource loading on critical threads and physics/building locks.
- No visual change is accepted as a performance fix until backed by before/after frame-time data on the target Android device.
- CI verifies no fog configuration, a wired native respawn entry point and the no-gray-backing survival HUD invariant. CI does not substitute for device validation.

## 7. Phase 1 implementation record

- Removed Filament FogOptions configuration entirely.
- Removed the gray background panel and gray bar tracks behind health/hunger/thirst.
- Converted current HUD utility panels, weapon slots, target bars, inventory boxes and fallback item tiles to hard-edged rectangles; only functional touch controls and authored item silhouettes retain circular/rounded geometry.
- Replaced the rounded death card with a hard-edged death overlay and explicit respawn action.
- Extracted death rendering and touch handling from the monolithic HudView into standalone `DeathScreenView.java`; the overlay is shown/hidden from the sampled native health state and invokes the existing `FilamentGameView.respawn()` -> `MainActivity.requestRespawn()` -> native atomic respawn request chain.
- Redesigned the death screen information hierarchy: critical-state heading, clear death title, world-entry respawn location, explicit inventory-retention state, large rectangular respawn action, and hunger/thirst retention note. The touch hitbox exactly matches the visible action.
- DeathScreenView uses the shared `GameUiTheme` palette and rectangle/text primitives; GameSettingsView already uses the same shared theme.
- HUD no longer draws the death panel or owns the respawn touch branch; this separates gameplay HUD responsibilities from recovery flow.
- Added a native respawn request that is consumed on the simulation thread and returns the player to the original world entry point. Current inventory and hunger/thirst meters are retained; the fixed-step accumulator is not reset inside the simulation loop.
- Added CI guards for no fog, respawn wiring and the unbacked vitals HUD.
- Removed unconditional per-vsync invalidation from the gameplay HUD; state/input changes and active feedback timers now schedule redraws. Pickup notices schedule a redraw at their expiry instead of requiring permanent redraws. This reduces avoidable UI-thread work, but target-device frame-time improvement is not yet measured.
- Full UI component migration and device performance diagnosis remain outstanding.


## 8. Visual direction correction (2026-12-31)

The previous military-industrial visual direction was explicitly rejected by the user as inconsistent with the actual game genre. ReactorNativeFPS is an open-world survival FPS, not a military simulator or tactical command game. Do not use camouflage, military olive-drab palettes, command-console motifs, artificial reactor-facility skylines or military briefing/death-screen language as the global UI identity. Preserve the separately confirmed hard-edged rectangular geometry and no-gray-backing vitals requirement.

New direction: natural open-world survival UI. Use warm charcoal overlays, weathered stone and wood neutrals, forest/moss greens, restrained clay/amber actions, terracotta danger states and river/water blue. Keep the HUD low-interference and let the world remain visually dominant. The start-menu backdrop depicts natural terrain (mountain ridges, treeline, river/valley) and must not imply vanilla artificial ruins, facilities or POIs. Functional touch controls remain shaped for usability; decorative panels stay square-edged.

Reference synthesis: Rust for inventory/crafting interaction patterns; The Long Dark for restrained survival-state presentation and natural atmosphere; Once Human for mobile information density and quick-access organization. These are interaction/art-direction references only; no proprietary art, icons, copy or exact layouts are to be copied.

Implementation begun: shared GameUiTheme tokens shifted from green-gray/amber industrial colors to warm earth, stone, moss, clay and water colors; StartMenuView backdrop replaced with an original natural landscape; InventoryScreenRenderer migrated from hard-coded green tactical colors to shared natural-survival theme tokens. This is an in-progress correction, not a claim that every screen is fully restyled.


## 9. Natural-survival theme rollout record (2026-12-31)

- `GameUiTheme.java`: replaced the green-gray/amber industrial palette with warm charcoal, weathered stone/wood neutrals, moss/sage green, clay/amber accents, terracotta danger and water blue. Rectangular geometry is unchanged.
- `StartMenuView.java`: removed the industrial/reactor-stack skyline; added an original layered mountain, treeline and river-valley backdrop. Lobby copy now describes open-world exploration, gathering, crafting and survival rather than an exclusion-zone operation.
- `InventoryScreenRenderer.java`: migrated its former hard-coded gray-green/olive slot, border, text and selected-state colors to shared `GameUiTheme` semantic tokens. It now contains no literal color values.
- `PerformanceMonitorView.java`: migrated the diagnostic panel's hard-coded olive/amber/gray colors to shared semantic tokens. Pause and death overlays already consumed shared tokens and therefore inherit the corrected palette.
- Commit sequence: `44e5696c6144dc8819cc884b692e740c8f345647` (shared palette), `67fe21902df04972d70179687f8765e3d291d3f9` (natural lobby backdrop/copy), `21c29158d6717bfad8c5f809496c5c773f21b0a4` (inventory semantic colors), `f6fa8dee4a6531f8a790d1351c130fa3eaff9e19` (lobby theme tokens), `6e23bdc7ea7bbd19bc8a79305af1106d43c1dd4c` (performance panel theme tokens).
- Static read-back confirms the lobby no longer contains reactor-stack/industrial-skyline art, the inventory renderer and performance panel no longer contain literal palette colors, and all affected files are present on the target branch.
- Android workflow #1692 (run ID `52985185082`) was created for the palette/lobby/inventory change set and was pending at the time of this record. No compile/APK/device result is claimed yet.
- Remaining art-direction work: inspect HUD, loading, container/crafting, item details, settings and all death/pause copy for military metaphors or stale palette literals; then complete the functional component split and validate with CI and device testing.


## 10. Loading, settings and gameplay HUD palette pass (2026-12-31)

- `MainActivity.LoadingView` now uses shared natural-survival theme tokens for background layers, heading, stage text, progress track, progress gradient and failure state. Copy changed from “隔离区 / 单人行动” to “开放世界 / 单人生存”; stage heading changed to “正在进入世界”. Progress remains driven by actual startup callbacks.
- `MainActivity.HudView` primary UI colors (vitals, survival bars, build actions, touch-control surfaces, weapon slots, target durability and contextual labels) now use semantic `GameUiTheme` tokens where the colors are part of the UI palette. Functional circular touch controls remain circular; this is an input affordance, not a decorative rounded panel.
- `GameSettingsView` panel, border and row text colors now use the same natural palette.
- Commits: `5c10120d13022da55f8ec8e03e54c748d57fb137` (loading/HUD initial palette pass), `d6c8f201b15d7bed6015159de30be4bfc832ef74` (settings), `25f1a7a8da7826e79cd637c3e517ea21ba0f36f8` (remaining HUD palette migration).
- Static read-back confirms the loading copy no longer references an exclusion zone, loading and gameplay HUD reference shared semantic tokens, and settings no longer has literal palette colors. A few literal HUD colors remain only for alpha shadows/gradient endpoints and explicit hit/impact effects; those require semantic review rather than blind replacement.
- CI state: the earlier Android workflow #1692 (run ID `52985185082`) was cancelled before a job ran. The latest code commits have not yet produced a verifiable completed Android build. Do not claim compilation, APK publication or device validation.


### Loading screen copy rule (2026-12-31)

The loading screen must not explain the game genre, mode, or premise. Do not display copy such as “开放世界 / 单人生存”, “NATIVE SURVIVAL / WORLD INITIALIZATION”, “正在进入世界”, or generic instructions such as “请保持游戏运行，首次进入可能需要更长时间”. Keep only the game name/logo, the actual live startup stage, percentage and real progress bar, over the natural world background. The stage text must come from the real startup callback/state (e.g. shader warmup); never replace it with a generic slogan or fabricate progress.


## 10. Image/drawable-driven UI implementation (2026-12-31)

The first implementation slice replaces the lobby's programmatically painted button plates with reusable Android drawable skins. `StartMenuView` now draws primary/secondary selector drawables and overlays the live button label in code. The drawable selectors provide normal, pressed, selected and disabled visual states; the touch handler tracks press/move/cancel and only activates when the same button is pressed and released inside its hit region. Dynamic text and navigation remain runtime-driven. Added resources under `app/src/main/res/drawable/`: primary and secondary selectors, normal/pressed/selected variants, and a shared disabled state. This is a first asset-driven component slice, not completion of the full lobby artwork or all game screens. The existing procedural landscape background remains unchanged and is still scheduled for replacement with a high-quality natural-scene image or real-time 3D presentation.


### Button art refinement (2026-12-31)

The lobby button state artwork was upgraded from basic shape drawables to authored Android VectorDrawable assets with rectangular double borders, inset lines and restrained corner accents. These remain scalable image assets; labels stay runtime text. This does not yet provide photographic/raster art for the lobby background or item icons.
