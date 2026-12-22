# Start menu and loading flow

## Entry flow
- Android launcher opens `StartMenuActivity`.
- The start screen uses a lightweight native Canvas view; it does not instantiate Filament or the game simulation.
- The local profile entry is explicitly a guest/local profile. No online authentication is claimed or simulated.
- Selecting **开始游戏** launches `MainActivity`, where the existing Filament initialization and loading callbacks run.

## Screens
- Local profile / sign-in entry
- Main menu: start game, player profile, system settings
- System settings entry page
- World loading overlay: progress, current initialization message, first-frame wait, and render-failure state

## Visual direction
Original UI artwork is drawn with Android Canvas: muted survival-industrial palette, distant abandoned-facility silhouettes, restrained amber highlights, and high-contrast touch targets. External game screenshots were used only as layout and mood references; no third-party game logos, screenshots, characters, or extracted assets are bundled.

## Current scope
The game remains local single-player. Online account login, server selection, cloud saves, and multiplayer are not presented as working features until their backend systems exist.
