# GLB game assets

## Runtime-approved model inventory

The game loads the following user-supplied GLB assets through the native cgltf / OpenGL ES renderer:

| Runtime model key | Source file | In-game role |
|---|---|---|
| stone_pickaxe | assets/model-pack/pickaxe_-_stone_ageprimal.glb | Starting first-person harvesting tool |
| stone_axe | assets/model-pack/fiexed_-_stone_axe_free.glb | Starting first-person tree-harvesting tool |
| ak47 | assets/model-pack/ak-47.glb | Active first-person automatic rifle |
| m1911 | app/src/main/assets/models/m1911.glb | Retained source asset; not loaded into the current runtime |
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

The Gradle prepareModelPackAssets task copies only the selected world and tool models into the APK under assets/models/. Other collected files remain in the source asset packs for later review and are not packaged by this task.

## Deferred assets

The graffiti AK-47 variant, DZJ-08 launcher, C4, sci-fi rocket, melee weapons/tools, and the 2,070-mesh tree.glb remain deferred. The standard AK-47 is now the active firearm; weapon selection uses dedicated HUD quick slots rather than a cycle button. The high-complexity tree remains deferred because of its draw-call cost.

## Runtime implementation

- cgltf.h parses GLB 2.0 and stb_image.h decodes embedded raster textures.
- Static world props are normalized from measured mesh bounds and drawn by the existing GLB/PBR renderer.
- tree_animate uses its first glTF animation clip for node-transform animation; it has no skin/skeleton.
- The new-game first-person loadout provides three direct-selection slots: AK-47, stone pickaxe, and stone axe. The AK-47 uses a 30-round magazine and automatic-fire input; weapon pickup and world-loot equipment are not implemented.
- Terrain remains the existing traversable height-field; imported assets are decorative/resource visuals, not a replacement for terrain collision.

## Gameplay and validation limits

The world now includes multi-hit harvesting for stone/ore/coal nodes and all three tree variants, target-based container opening, and short-range stone-tool melee damage against animals. Depleted resources are removed from the render scene and Jolt static collision world. Inventory persistence, crafting, weapon pickup/equipment, and world-save serialization are not implemented.

A successful CI build verifies compilation and APK packaging, not the appearance, scale, animation quality, frame time, or thermal behavior on a physical Android device.

## Asset authorization

These models were supplied by the user. Their individual upstream redistribution licenses and attribution requirements have not yet been independently verified. Confirm each source license before public/commercial redistribution of the APK or model files.


## First-person view-model alignment

- The axe and pickaxe each derive their own camera-space transform from their own Filament bounding box. They no longer reuse the pickaxe's center and scale.
- No first-person arm or hand model is currently loaded; the active stone tool is rendered independently in camera space.
