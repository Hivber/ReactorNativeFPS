# ReactorNativeFPS

Native Android first-person shooter prototype set inside a fictional nuclear power plant.

## Technology

- Android native Activity + `GLSurfaceView`
- C++17 gameplay/rendering layer
- OpenGL ES 3.0
- JNI bridge between Java and C++
- Initial target ABI: `arm64-v8a`

## Visual and gameplay direction

The target is a grounded, tactical extraction-shooter presentation: readable weapon silhouettes, equipped operators, military equipment, industrial interiors, loot containers, restrained colors, and deliberate first-person combat pacing. PUBG and Arena Breakout are visual/gameplay references only. All project models and textures must be original; do not copy, rip, or redistribute their proprietary assets, maps, UI, audio, or branding.

## Original GLB blockout assets

The procedural model source is `tools/generate_models.py`. GitHub Actions generates and validates these glTF 2.0 binary assets:

- `tactical_rifle.glb` — modular generic rifle blockout (receiver, barrel, handguard, stock, magazine, optic and rails)
- `service_pistol.glb` — sidearm blockout
- `tactical_operator.glb` — full-body operator with helmet, plate carrier, backpack, gloves, knee pads and pouches
- `industrial_supply_crate.glb` — industrial loot/supply crate

These are first-pass low-poly blockout meshes with PBR material definitions, not final photorealistic production assets. They are generated as a downloadable Actions artifact and committed under `assets/models/` by the workflow. The renderer still needs a GLB asset-loading path before these files appear in-game; their presence in the repository does not imply runtime integration.

## Build and testing status

Repository initialization and the first asset source are in progress. The Android/NDK CI build is not yet verified. Do not treat this repository as a release APK until an Actions build succeeds and the APK is smoke-tested on an ARM64 device.

## Planned build flow

GitHub Actions is the cloud build environment for Android SDK/NDK compilation and asset generation. Termux is used to download, install, and test generated APKs on-device.
