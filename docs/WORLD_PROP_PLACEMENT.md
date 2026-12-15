# World prop placement

## Included approved assets
- `barrel.glb`: industrial service zone.
- `ammo_box.glb`: supply outposts on both sides of the current terrain.
- `treasure_chest.glb`: rare exploration containers.

## Runtime behavior
- Models are loaded through the existing GLB/PBR renderer.
- Model bounds are measured from loaded mesh primitives; instances are normalized to target heights and grounded on `landscapeHeight(x,z)`.
- Placement uses a persistent random seed stored in Android SharedPreferences (`reactor_world/seed`). The seed is generated automatically and is not player-entered.
- Re-entering the app keeps the same placement seed. This is a placement seed for the current single-world prototype; full world save slots and seed-driven terrain generation are not implemented here.
- Props are distance-culled. Treasure chests are sparse and use a shorter draw distance because the approved source mesh has approximately 103,330 triangles.
- Placement is visual only in this change: loot interaction, pickup, inventory persistence, physics collision, and world save serialization remain separate gameplay work.
