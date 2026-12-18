# GLB game assets

## Runtime-approved model inventory

The game loads the following user-supplied GLB assets through the native cgltf / OpenGL ES renderer:

| Runtime model key | Source file | In-game role |
|---|---|---|
| m1911 | app/src/main/assets/models/m1911.glb | First-person handgun |
| barrel | app/src/main/assets/models/barrel.glb | Industrial prop |
| ammo_box | app/src/main/assets/models/ammo_box.glb | Supply prop |
| treasure_chest | app/src/main/assets/models/treasure_chest.glb | Rare container prop |
| stone | assets/model-pack/stone.glb | Stone resource node |
| iron_ore | assets/model-pack/iron_ore_free.glb | Iron ore resource node |
| coal_burlap | assets/model-pack/coal_burlap.glb | Coal supply prop |
| wooden_box | assets/model-pack/wooden_box.glb | Wooden storage prop |
| wooden_storage_box | assets/model-pack/wooden_box存储.glb | Alternate storage prop |
| bonfire | assets/model-pack/lowpoly_bonfire.glb | Campfire prop |
| cliff_shrub | assets/model-pack/cliff_shrub_for_terrain.glb | Vegetation |
| dry_grass | assets/model-pack/dry_grass.glb | Ground vegetation |
| tree_animate | assets/model-pack/tree_animate.glb | Animated tree |

The Gradle prepareModelPackAssets task copies only the selected nine models into the APK under assets/models/. Other collected files remain in assets/model-pack/ for later review and are not packaged by this task.

## Deferred assets

The AK-47 variants, DZJ-08 launcher, C4, sci-fi rocket, melee weapons/tools, and the 2,070-mesh tree.glb are not activated in gameplay in this integration. The current game has no weapon switching, melee combat, pickup/inventory, or resource-harvesting interaction system; the high-complexity tree also presents an avoidable draw-call risk. They remain available in the source model pack for a later feature-specific integration.

## Runtime implementation

- cgltf.h parses GLB 2.0 and stb_image.h decodes embedded raster textures.
- Static world props are normalized from measured mesh bounds and drawn by the existing GLB/PBR renderer.
- tree_animate uses its first glTF animation clip for node-transform animation; it has no skin/skeleton.
- The M1911 remains the only active first-person firearm.
- Terrain remains the existing traversable height-field; imported assets are decorative/resource visuals, not a replacement for terrain collision.

## Gameplay and validation limits

World placement is visual only. Resource harvesting, container opening, pickup, inventory persistence, collision, physics, and world-save serialization are not implemented by this asset integration.

A successful CI build verifies compilation and APK packaging, not the appearance, scale, animation quality, frame time, or thermal behavior on a physical Android device.

## Asset authorization

These models were supplied by the user. Their individual upstream redistribution licenses and attribution requirements have not yet been independently verified. Confirm each source license before public/commercial redistribution of the APK or model files.
