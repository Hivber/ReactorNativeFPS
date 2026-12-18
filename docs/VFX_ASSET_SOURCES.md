# VFX Asset Source Review

## Selected external source

- Pack: Kenney Particle Pack 1.1
- Publisher: Kenney Vleugels (Kenney.nl)
- Source repository: https://github.com/Calinou/kenney-particle-pack
- Original pack page: https://kenney.nl/assets/particle-pack
- License: Creative Commons Zero 1.0 (CC0)
- License text: https://github.com/Calinou/kenney-particle-pack/blob/master/LICENSE.txt
- The upstream license explicitly permits personal and commercial use; attribution is appreciated but not required.

## Candidate textures for ReactorNativeFPS

The following source textures have been imported into `app/src/main/assets/vfx/kenney/` and are checked by Android CI:

| File | Intended use |
|---|---|
| `muzzle_01.png` | First-person weapon muzzle flash |
| `spark_04.png` | Short-lived impact / hit sparks |
| `smoke_05.png` | Weapon smoke and impact dust |
| `circle_05.png` | Ground impact / blast ring |

Direct source paths:
- https://github.com/Calinou/kenney-particle-pack/blob/master/addons/kenney_particle_pack/muzzle_01.png
- https://github.com/Calinou/kenney-particle-pack/blob/master/addons/kenney_particle_pack/spark_04.png
- https://github.com/Calinou/kenney-particle-pack/blob/master/addons/kenney_particle_pack/smoke_05.png
- https://github.com/Calinou/kenney-particle-pack/blob/master/addons/kenney_particle_pack/circle_05.png

The original CC0 license notice is included at `app/src/main/assets/licenses/Kenney-Particle-Pack-CC0.txt`.

Current runtime use: `muzzle_01.png`, `spark_04.png`, and `smoke_05.png` are decoded by the HUD and composited as a short weapon muzzle-flash / spark / smoke sequence. `circle_05.png` and `fire_01.png` are bundled for subsequent world-space impact and fire VFX integration; they are not yet active in the scene.

## Integration constraints

- Keep the original PNG alpha channels; do not flatten against a black background.
- Use additive blending for muzzle flashes and sparks, alpha blending for smoke and dust.
- Use a bounded effect pool and cap simultaneous particles on low-end Android devices.
- Effects must be positioned in world space for impact and explosion feedback; a screen-space muzzle flash is only a temporary fallback.
- Do not add procedural scene-object geometry. Billboard/sprite rendering is a rendering primitive, not a replacement for world models.
- The imported textures are source assets; full world-space impact/explosion emitters and a pooled 3D particle system are still not implemented.
