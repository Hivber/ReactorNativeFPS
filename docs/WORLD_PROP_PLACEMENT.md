# World prop placement

## Runtime models

- barrel: industrial service zone.
- ammo_box: supply outposts.
- treasure_chest: sparse exploration containers.
- stone and iron_ore: resource-node visuals.
- coal_burlap: coal supply visual.
- wooden_box and wooden_storage_box: storage-area props.
- bazooka_rocket_launcher_low_poly: one static weapon-display/loot prop near the northern supply area; pickup/equipment behavior is not yet implemented.
- cc0_free_low_poly_military_crate: low-poly supply-crate props in the industrial supply area.
- openable_crate__loot_box___chest: static loot-container props in the eastern supply area; lid animation and storage interaction are not yet implemented.
- bonfire: campfire prop.
- cliff_shrub, dry_grass, and tree_animate: authored vegetation assets.

## Runtime behavior

- All props use the existing GLB/PBR renderer; no replacement geometry is generated.
- Model bounds are measured from loaded mesh primitives; instances are normalized to target heights and grounded on landscapeHeight(x,z).
- tree_animate plays its first glTF node-animation clip. It has no skin/skeleton and does not use VRM/VRMA.
- Placement uses the persistent Android SharedPreferences value reactor_world/seed. The seed is generated automatically and is not player-entered.
- Re-entering the app keeps the same placement layout. This is a placement seed for the current prototype, not seed-driven terrain generation.
- Props are distance-culled. Treasure chests use a shorter draw distance; vegetation uses separate limits.
- Resource nodes and all three tree types now use target-based multi-hit harvesting. Stone/ore/coal require the pickaxe; trees require the axe. Each hit grants 1–2 matching resources and depletion grants an additional 3–6.
- Depleted node IDs are removed from the native world list, their Filament entities are removed on the next render synchronization, and the Jolt static world is rebuilt without the depleted node's collider.
- Container opening remains separate from resource harvesting. Full inventory persistence, world-state serialization, and weapon pickup/equipment remain unfinished.
- tree.glb is deliberately excluded because its 2,070 meshes and 3,713 nodes create a high scene traversal/draw-call risk. The AK-47 variants, DZJ-08 launcher, C4, sci-fi rocket, and melee tools are deferred until weapon/equipment/inventory interactions exist.
