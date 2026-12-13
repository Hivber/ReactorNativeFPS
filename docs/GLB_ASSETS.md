# GLB game assets

## Integrated higher-detail weapon assets

The primary and secondary weapon files are fetched at build time from the immutable CDN paths below. They are separate GLB 2.0 files, authored in metres with +Y up and +Z forward.

| Runtime file | Source model | Geometry | License |
|---|---|---:|---|
| `tactical_rifle.glb` | [Assault carbine](https://3dassets.dev/assets/fps-weapon-set-and-firing-range-assault-carbine-5a5b3ffe) | 11,324 triangles, 7 meshes, 5 materials | CC0 1.0 |
| `service_pistol.glb` | [Service pistol](https://3dassets.dev/assets/fps-weapon-set-and-firing-range-service-pistol-e6a0f894) | 10,024 triangles, 6 meshes, 4 materials | CC0 1.0 |

Source pack: [FPS Guns and Shooting Range](https://3dassets.dev/packs/fps-weapon-set-and-firing-range). License: [CC0 1.0 Universal](https://creativecommons.org/publicdomain/zero/1.0/). The source pack states that models may be modified, redistributed, and used in commercial products without attribution. Model CDN URLs and expected byte sizes are pinned in `tools/fetch_game_assets.sh`; the script validates GLB magic, version, declared length, and exact file size before Gradle packages the assets.

## Remaining prototype assets

| Runtime file | Current status |
|---|---|
| `tactical_operator.glb` | Original procedural low-poly placeholder; not yet a rigged character |
| `industrial_supply_crate.glb` | Original procedural placeholder; not yet a detailed environment prop |

## Runtime implementation

- `cgltf.h` (MIT) parses GLB 2.0 data from Android asset byte arrays.
- `glb_models.cpp` uploads each primitive to OpenGL ES 3.0 vertex / index buffers.
- POSITION / NORMAL accessors, node world transforms, triangle indices, and material base-color factors are handled.
- The renderer draws the selected weapon in camera space and places operator / crate models in world space.
- If a model fails to load, the existing primitive blockout remains as a fallback for the weapon and enemy targets.

## Current renderer limitations

The imported weapons are materially higher-density static models. The native renderer now reads metallic and roughness factors and applies a camera-aware specular lighting approximation with inverse-transpose normal transforms. It is not a full GGX glTF metallic-roughness BRDF and does not yet sample embedded image textures, process skinning / skeletal animation, play glTF animation clips, or support material alpha modes. The source pistol contains rigid animation clips, but this renderer currently does not play them. The operator has no rig or animation.

The model geometry is intended for visual game use and is not a real-world weapon construction specification.

## Fetch assets locally

Run `bash tools/fetch_game_assets.sh` before building locally. GitHub Actions runs this automatically. The fetched files are placed in `app/src/main/assets/models/` and are not committed as opaque binary blobs.

## PUBG-style mobile HUD and first-person weapon axis

The Android overlay draws a left virtual-stick area and independent FIRE, ADS, JUMP, CROUCH, RELOAD, and SWAP controls. HUD pointer IDs are tracked independently and routed to native state, while unclaimed touches pass through to the GL view for camera look. The native movement / look / firing input remains multi-touch capable.

The weapon assets in this pack specify +Z as their front / muzzle axis. The first-person transform must map that local +Z axis to the camera forward vector. The previous transform mapped +Z to camera backward, which caused the muzzle to point at the player; this is corrected with a 180-degree local-Y orientation while preserving a right-handed basis.
