# UI Component Migration

Branch: `ui/pubg-mobile-inspired-overhaul`

## Rendering architecture

- Filament remains responsible for the real-time 3D game world.
- Android native Views are used for persistent screen UI, layout, panels, buttons, text, progress indicators, and navigation.
- `ReactorUiKit` provides shared visual primitives and interaction states.
- ConstraintLayout and Lottie are available for future constraint-based screens and vector motion.
- `HudView` remains the multi-touch input router and draws only transient combat feedback (muzzle flash, hit markers, damage numbers, and damage vignette). Persistent HUD controls are rendered by `GameHudComponentsView`.

## Migrated surfaces

- Start lobby: `StartMenuActivity` uses native LinearLayout/FrameLayout/TextView components.
- Shared UI primitives: `ui/ReactorUiKit.java`.
- Gameplay HUD: `GameHudComponentsView` renders status, compass, control affordances, weapon strip, building controls, contextual interaction, and death state.
- Inventory: `GameInventoryView` renders equipment, 24 inventory slots, catalog vector icons, use/move/split, and crafting actions using existing simulation APIs.
- Graphics settings: `GameSettingsView` uses native components and retains SharedPreferences plus Filament settings application.
- Loading: `MainActivity.LoadingView` uses native labels and ProgressBar; progress still comes from renderer callbacks.
- Performance diagnostics: `PerformanceMonitorView` uses native components and retains CSV export.\n- Single-player debug console: `GameDebugConsoleView` replaces the custom GLES overlay with native buttons while preserving the existing cheat and model-spawn actions.

## Remaining work before calling the UI migration complete

1. Replace the temporary 2D lobby backdrop with a dedicated Filament 3D lobby scene and an animated character/weapon presentation.
2. Implement actual character, storage, and crafting pages; current lobby navigation deliberately reports unimplemented pages rather than simulating functionality.
3. Replace the legacy GLES cheat/management overlay with native reusable components, preserving all debug actions and touch behavior.
4. Review container loot presentation and building-mode interaction panels for full component-based presentation.
5. Run Android compilation, static checks, and device-level multi-touch/UI regression tests before enabling the UI branch CI trigger again.

## CI policy

The automatic push trigger for this migration branch is temporarily disabled in `.github/workflows/android.yml` while the migration is in progress. Re-enable it only after the remaining work and verification are complete. The workflow remains available for manual dispatch.
