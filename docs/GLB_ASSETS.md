# GLB game assets

## Integrated weapon assets

The first-person weapons are fetched at build time from fixed GLB 2.0 URLs. Both are CC0 1.0 Universal assets.

| Runtime file | Source model | Geometry | License |
|---|---|---:|---|
| `tactical_rifle.glb` | [Assault carbine](https://3dassets.dev/assets/fps-weapon-set-and-firing-range-assault-carbine-5a5b3ffe) | ~49.8k triangles (source listing) | CC0 1.0 |
| `service_pistol.glb` | [Service pistol](https://3dassets.dev/assets/fps-weapon-set-and-firing-range-service-pistol-e6a0f894) | 10,024 triangles | CC0 1.0 |

Source pack: [FPS Guns and Shooting Range](https://3dassets.dev/packs/fps-weapon-set-and-firing-range). License: [CC0 1.0 Universal](https://creativecommons.org/publicdomain/zero/1.0/). The CDN URLs and expected byte sizes are pinned in `tools/fetch_game_assets.sh`; CI validates GLB magic, version, declared length and exact size.

## Reactor primary-loop assembly

- Runtime file: reactor_primary_loop.glb.
- Source: [PWR primary loop inside a containment building, cutaway](https://www.innerscene.com/tools/library/3d-parts/pwr-primary-loop-inside-a-containment-building-cutaway-39f1c0da).
- License: CC0 public domain, according to the source listing.
- The 2.3 MB GLB depicts a pressurized-water-reactor primary system, including the reactor vessel, two steam generators, coolant pumps, pressurizer, hot/cold legs, containment cutaway and polar crane. The source declares real-world dimensions of approximately 44.4 × 44.4 × 66.2 m.
- The runtime uses this as the central reactor assembly, with the previous procedural cylinder retained as a fallback if GLB loading fails. Final scale, pivot alignment and visual quality still require in-game review on Android.

## Steam generator and electrical control cabinet

- Runtime files: steam_pressuriser_cutaway.glb and control_cabinet_open.glb.
- Sources: [Steam generator (U-tube) and pressuriser, cutaways](https://www.innerscene.com/tools/library/3d-parts/steam-generator-u-tube-and-pressuriser-cutaways-dcac9379) and [Populated control cabinet, door open](https://www.innerscene.com/tools/library/3d-parts/control-cabinet-800-x-1000-x-300-populated-door-open-7ecc0a35).
- License: CC0 public domain, as stated on the source pages.
- The steam-generator set includes cutaway internals, tube bundle, separators, feedwater/steam nozzles and a pressuriser with heaters and relief valves. The cabinet exposes a populated industrial control panel with PLC, power supplies, contactors, relays, breakers and terminal runs.
- Both are loaded as static GLB scene assets. Scale and placement are initial blockout values and require in-game visual QA.

## Industrial environment props

- Runtime files: industrial_pipe_segment.glb and industrial_pipe_valve.glb.
- Source: Grab3D Cozy Industrial & Factory Kit — [Industrial Pipe Segment](https://grab3d.com/models/props/pipe-segment/) and [Pipe Gate Valve](https://grab3d.com/models/props/pipe-valve/).
- License: CC0 1.0 Universal. The source pages identify both downloads as free for personal and commercial use, without attribution.
- The pipe segment is a modular 2 m straight pipe with bolted flanges and a support; the valve asset has a separate handwheel mesh. Both include embedded 2K Base Color, Roughness, Metallic and Normal maps.
- Android builds fetch the direct GLB download URLs and validate GLB 2.0 structure, embedded images, materials, and Base Color / Normal texture references before packaging.
- These are the first imported modular industrial props; they do not replace the complete reactor vessel, cooling loops, structural steelwork, or hand-authored environment material set.

## Enemy character

- Runtime file: `black_ops_operator.glb`
- Source: [Gobkit Free Character Pack Vol.22 — BlackOpsOperator](https://gobkit.com/freebies/human022/BlackOpsOperator.glb)
- License: CC0 1.0 (public domain; commercial use and redistribution permitted).
- Source metadata declares a rigged, low-poly character with 30 FPS clips: Idle, Walk, Run, Death, Hit, Attack and Special.
- The runtime plays Idle / Walk during pursuit, Hit after taking a non-lethal shot, Attack during melee contact, and Death after the enemy is defeated. Hit / Attack / Death use non-looping playback.

## Runtime implementation

- `cgltf.h` (MIT) parses GLB 2.0 data.
- `stb_image.h` (public domain / MIT dual license) decodes embedded raster textures.
- Vertex attributes: POSITION, NORMAL and TEXCOORD_0. JOINTS_0 / WEIGHTS_0 are read for skinned primitives.
- PBR materials: base-color factor and embedded base-color texture, metallic-roughness factor and texture, and linear tangent-space normal texture. Base-color textures use sRGB sampling; metallic/roughness and normal data remain linear.
- Reactor environment geometry receives procedurally generated 512×512 industrial albedo, tangent-space normal, and packed AO/roughness/metallic (ORM) maps. These are generated in memory per GL context, mipmapped, tiled in world space with triplanar projection, and applied to the floor, walls, pipes, structural details and primitive props. This is a procedural material, not a hand-authored or scanned high-resolution texture set; it adds surface breakup but does not add geometric silhouette detail.
- Environment shader: GGX microfacet BRDF with Schlick Fresnel and Smith-Schlick geometry approximation, sampled per-pixel roughness / metalness, and ambient-occlusion modulation. Camera position is supplied per frame for view-dependent specular response.
- Node animation: LINEAR, STEP and CUBIC_SPLINE translation / scale channels; quaternion rotations use slerp for LINEAR / STEP.
- Skinned characters: CPU linear-blend skinning (four influences per vertex) updates the dynamic vertex buffer before draw.
- Primitive fallback remains for the enemy if the external GLB fails to load.

## Known rendering limits

- The procedural reactor material is a single shared industrial finish; per-surface material authoring, baked AO/lightmaps, shadow maps, reflection probes / screen-space reflections, and physically based shadowing are still outstanding.
- No morph-target animation, GPU skinning, KHR_texture_basisu / WebP decoding, alpha blend / mask material handling, or full glTF texture-transform extension support.
- CPU skinning cost and sustained frame rate still require physical-device measurement. The current five-enemy scene can make high-poly skinned characters expensive; any replacement soldier asset must be tested with an appropriate LOD or baked normal workflow before runtime integration.
- Weapon GLB clips are played using the first imported clip as a looping presentation animation; dedicated fire / reload clip selection and weapon-part gameplay synchronization remain to be implemented.
- Enemy gameplay selects Idle / Walk during pursuit, Hit after non-lethal damage, Attack during melee contact, and Death after defeat. These transitions resolve the named clips (Idle / Walk / Hit / Attack / Death) at model load time instead of assuming fixed source ordering; fallback indices preserve compatibility if a legacy asset omits names.

## Fetch assets

Run `bash tools/fetch_game_assets.sh` before local builds. GitHub Actions does this automatically. Downloaded files are placed in `app/src/main/assets/models/` and are not committed as opaque binary blobs.

## Touch controls and weapon axis

The Android overlay tracks each pointer independently. The FIRE pointer is also routed to native look input, so a player can hold fire and drag to control camera / recoil while other fingers move or use ADS.

Weapon GLBs are authored with +Z as their front / muzzle axis. The first-person transform maps local +Z to camera forward, preventing the muzzle from pointing back toward the player.
