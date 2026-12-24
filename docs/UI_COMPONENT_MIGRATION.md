# UI Component Migration

Branch: `ui/pubg-mobile-inspired-overhaul`

## Rendering architecture

- Filament remains responsible for the real-time 3D game world and the lobby character stage.
- Android native Views are used for persistent screen UI, layout, panels, buttons, text, progress indicators, and navigation.
- `ReactorUiKit` provides shared visual primitives and interaction states.
- `HudView` remains the multi-touch input router and draws only transient combat feedback (muzzle flash, hit markers, damage numbers, and damage vignette). Persistent HUD controls are rendered by `GameHudComponentsView`.

## Migrated surfaces

- Lobby: `StartMenuActivity` uses native components and embeds `LobbySceneView`, a Filament stage loading the repository's `tactical_operator.glb`.
- Character page: shows the live lobby model and links to the Filament model inspector. The inspector includes the operator, M1911, and barrel models.
- Warehouse and crafting navigation: routes into the running game and opens the actual inventory. Crafting requests are exposed in the inventory action row; there is no separate crafting workbench screen yet.
- Shared UI primitives: `ui/ReactorUiKit.java`.
- Gameplay HUD: `GameHudComponentsView` renders status, compass, control affordances, weapon strip, building controls, contextual interaction, and death state.
- Inventory: `GameInventoryView` renders 24 inventory slots, catalog icons, touch drag-and-drop with a white target-slot outline, tap-to-select fallback, explicit item use, move/split, and crafting actions using existing simulation APIs. Dragging previews the destination while held and submits the move only on release. During a drag, a red drop zone appears at the bottom; releasing there queues a world-drop transaction. The item appears near the player, can be picked up by aiming at it and using the existing interact action, and persists in world saves (v2; v1 saves remain readable). Selecting a consumable no longer immediately consumes it; use is a separate action.
- Container interaction: opening a targeted container invokes the existing native loot transfer and opens the inventory view so collected items can be inspected. There is not yet a separate two-column container/player loot interface.
- Graphics settings: `GameSettingsView` uses native components and retains SharedPreferences plus Filament settings application. The lobby settings route opens this live panel.
- Loading: `MainActivity.LoadingView` uses native labels and ProgressBar; progress still comes from renderer callbacks.
- Performance diagnostics: `PerformanceMonitorView` uses native components and retains CSV export.
- Single-player debug console: `GameDebugConsoleView` replaces the custom GLES overlay with native buttons while preserving the existing cheat and model-spawn actions.

## Remaining verification and polish

1. Verify the 3D lobby composition, operator scale, lighting, shadow quality, and animation on a real Android device. The scene plays the first embedded animation when the GLB contains one; no animation clip is assumed.
2. Implement a real character equipment/loadout data model and equip/unequip commands; the current character page is model presentation only and the equipment labels in inventory are not interactive slots.
3. Implement a native container/player two-column loot interface. The current native interaction transfers available loot directly into the player inventory and has no separate container inventory state exposed to Java.
4. Review building-mode panel layout, landscape safe areas, multi-touch input routing, and accessibility on device.
5. Complete Android CI and device-level regression tests before treating this branch as release-ready.

## UI regression tests

- `app/src/androidTest/java/com/terracore/reactor/UiRegressionTest.java` covers lobby navigation into the real inventory, graphics-settings entry and FPS preference persistence, and simultaneous movement/fire pointers including pointer-up and ACTION_CANCEL release.
- Android CI compiles both the ARM64 debug APK and the instrumentation test APK. Compilation does not execute device-dependent tests.
- On a connected ARM64 Android device, run `gradle --no-daemon :app:connectedDebugAndroidTest` (or install the app and test APK and run the instrumentation runner with `adb shell am instrument -w com.terracore.reactor.test/androidx.test.runner.AndroidJUnitRunner`).
- A passing device run is required before marking multi-touch and UI regression verification complete. CI compilation alone is not a real-device test.

## CI policy

The Android workflow now includes `ui/pubg-mobile-inspired-overhaul` in its push trigger. Run #1292 was queued for the current UI branch; it must complete successfully before claiming build verification. A successful CI build still does not replace on-device UI and multi-touch testing.
